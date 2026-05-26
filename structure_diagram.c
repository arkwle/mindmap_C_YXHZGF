#include "mindset.h"
#include "lvgl.h"
#include "safety_protection.h"

#define ZONE_STRUCTURE    3

// 结构框图文件头
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t component_count;
    uint16_t connection_count;
    uint16_t image_count;
} __attribute__((packed)) StructFileHeader;

typedef struct {
    int id;
    ComponentType type;
    int x;
    int y;
    int width;
    int height;
    char text[64];
} __attribute__((packed)) StructComponentData;

typedef struct {
    int start_id;
    int end_id;
    char label_text[64];
} __attribute__((packed)) StructConnectionData;

// 全局变量
#define MAX_COMPONENTS 50
#define MAX_CONNECTIONS 100

static Component *components[MAX_COMPONENTS];
static int component_count = 0;
static Connection *connections[MAX_CONNECTIONS];
static int connection_count = 0;
static Component *selected_component = NULL;
lv_obj_t *structure_content = NULL;
static lv_obj_t *connect_btn = NULL;
Component *editing_component = NULL;
static int component_id_counter = 0;

// 拖拽相关变量
static ComponentType drag_component_type = -1;
static int is_dragging_component = 0;
static lv_obj_t *drag_preview = NULL;
bool comp_node_dragging = false;
int comp_drag_start_x = 0;
int comp_drag_start_y = 0;
int comp_drag_touch_start_x = 0;
int comp_drag_touch_start_y = 0;
static int comp_drag_prev_touch_x = 0;  // 拖动上一帧触摸位置
static int comp_drag_prev_touch_y = 0;

// 连线相关变量
static int link_state = 0; // 0 = 未开启，1 = 已开启/等待选组件
Component *start_component, *end_component;

// 外部变量声明
extern lv_obj_t *editing_textarea;
extern lv_obj_t *thinking_keyboard;
extern lv_obj_t *structure_keyboard;
extern lv_obj_t *thinking_pinyin_ime;
extern lv_obj_t *structure_pinyin_ime;
extern lv_obj_t *main_screen;
extern lv_obj_t *thinking_screen;
extern lv_obj_t *structure_screen;

// 连线标签编辑状态
Connection *editing_line_label_conn = NULL;

// 结构框图图片管理
#define MAX_STRUCT_IMAGES 10
static uint8_t struct_image_slot = 0;
static uint8_t *struct_image_buffers[MAX_STRUCT_IMAGES];
static lv_img_dsc_t *struct_image_structs[MAX_STRUCT_IMAGES];
static char struct_image_filenames[MAX_STRUCT_IMAGES][256];
static lv_obj_t *struct_image_objects[MAX_STRUCT_IMAGES];

static lv_obj_t *struct_img_preview = NULL;
static lv_obj_t *struct_img_overlay = NULL;
static lv_obj_t *struct_img_confirm_btn = NULL;
static lv_obj_t *struct_img_cancel_btn = NULL;
static uint8_t *struct_cur_img_buffer = NULL;
static lv_img_dsc_t *struct_cur_img_dsc = NULL;
static bool struct_img_dragging = false;
static int struct_img_drag_sx = 0, struct_img_drag_sy = 0;
static int struct_img_touch_start_x = 0, struct_img_touch_start_y = 0; // 长按检测用，不被拖动覆写
static bool struct_img_menu_showing = false;

// 函数声明
void component_long_press_cb(lv_event_t *e);
void component_delete_button_cb(lv_event_t *e);
void component_cancel_button_cb(lv_event_t *e);
void component_timer_click_event(lv_timer_t * timer);
static void textarea_value_changed_cb(lv_event_t *e);
void export_btn_cb(lv_event_t *e);
void open_btn_cb(lv_event_t *e);
void struct_file_select_cb(lv_event_t *e);
void struct_cancel_btn_cb(lv_event_t *e);
void save_btn_cb(lv_event_t *e);

// 连线标签回调声明
static void struct_line_label_click_cb(lv_event_t *e);
static void struct_line_label_timer_cb(lv_timer_t *t);
static lv_obj_t *create_line_label(lv_obj_t *parent, int x1, int y1, int x2, int y2);

// 连线标签双击检测状态（文件级静态变量，供定时器回调重置）
static int struct_line_label_click_count = 0;
static lv_timer_t *struct_line_label_click_timer = NULL;

// 图片管理函数声明
static void struct_image_file_select_cb(lv_event_t *e);
static void struct_image_confirm_cb(lv_event_t *e);
static void struct_image_cancel_edit_cb(lv_event_t *e);
static void struct_image_drag_start_cb(lv_event_t *e);
static void struct_image_drag_cb(lv_event_t *e);
static void struct_image_drag_end_cb(lv_event_t *e);
static void struct_image_long_press_cb(lv_event_t *e);
static void struct_image_delete_cb(lv_event_t *e);
static void struct_img_cancel_btn_cb(lv_event_t *e);

// 组件双击检测变量
static lv_timer_t *component_timer_click = NULL;
static char component_click_count = 0;

// 组件栏按钮信息
typedef struct {
    const char *name;
    ComponentType type;
} ComponentBtnInfo;

static ComponentBtnInfo component_btns[] = {
    {"矩形", COMPONENT_RECTANGLE},
    {"圆角", COMPONENT_ROUNDED_RECT},
    {"菱形", COMPONENT_DIAMOND},
    {"平行", COMPONENT_PARALLELOGRAM},
    {"梯形", COMPONENT_TRAPEZOID},
    {"圆形", COMPONENT_CIRCLE},
    {"箭头", COMPONENT_ARROW},
    {"文本", COMPONENT_TEXT_BOX}
};

// 创建结构框图组件
Component *create_component(ComponentType type, int x, int y, const char *text) {
    if (component_count >= MAX_COMPONENTS) return NULL;
    
    Component *comp = (Component *)sdram_malloc(sizeof(Component));
    if (!comp) return NULL;
    
    comp->id = component_id_counter++;
    comp->type = type;
    comp->x = x;
    comp->y = y;
    // 圆形初始尺寸120×120，其他120×70
    if (type == COMPONENT_CIRCLE) {
        comp->width = 120;
        comp->height = 120;
    } else {
        comp->width = 120;
        comp->height = 70;
    }
    comp->scale = 1.0f;
	  comp->head = NULL;
    comp->obj = lv_btn_create(structure_content);
    lv_obj_remove_style_all(comp->obj);
    lv_obj_set_size(comp->obj, comp->width, comp->height);
    lv_obj_add_event_cb(comp->obj, draw_shape_cb, LV_EVENT_DRAW_MAIN_BEGIN, comp);
	  
    
    lv_obj_set_pos(comp->obj, x - comp->width/2, y - comp->height/2);
    
    // 创建标签
    comp->label = lv_label_create(comp->obj);
    lv_label_set_text(comp->label, text);
    lv_obj_set_style_text_font(comp->label, &chinese_font_24, 0);
    lv_obj_center(comp->label);
    
    // 添加点击事件回调
    lv_obj_add_event_cb(comp->obj, component_event_cb, LV_EVENT_ALL, comp);
	lv_obj_add_event_cb(comp->obj, comp_node_drag_start_cb, LV_EVENT_PRESSED, comp);
    lv_obj_add_event_cb(comp->obj, comp_node_drag_cb, LV_EVENT_PRESSING, comp);
    lv_obj_add_event_cb(comp->obj, comp_node_drag_end_cb, LV_EVENT_RELEASED, comp);
	lv_obj_set_user_data(comp->obj, comp);
    
    components[component_count++] = comp;
    return comp;
}

// 拖动开始回调
void comp_node_drag_start_cb(lv_event_t *e) {
    Component *node = (Component *)lv_event_get_user_data(e);
    if (!node) return;
    lv_obj_clear_flag(structure_content, LV_OBJ_FLAG_SCROLLABLE);
    comp_node_dragging = true;
    if(link_state){
			start_component = node;
		}
    // 获取触摸位置
    lv_indev_t *indev = lv_event_get_indev(e);
    if (indev) {
        lv_point_t point;
        lv_indev_get_point(indev, &point);
        comp_drag_start_x = node->x;
        comp_drag_start_y = node->y;
		// 长按检测用的触摸起始位置（不被拖动覆写）
		comp_drag_touch_start_x = point.x;
		comp_drag_touch_start_y = point.y;
		// 拖动用的触摸位置追踪
		comp_drag_prev_touch_x = point.x;
		comp_drag_prev_touch_y = point.y;
    }
}

// 拖动结束回调
void comp_node_drag_end_cb(lv_event_t *e) {
    Component *node = (Component *)lv_event_get_user_data(e);
    if (!node) return;
	  static lv_point_t point;
	  lv_indev_get_point(lv_indev_get_act(), &point);
	  if(link_state){
				end_component = find_touch_component(point);
				clear_connection_line();
				if(end_component != NULL){
						add_connection(start_component, end_component);
			  }
		}
    lv_obj_add_flag(structure_content, LV_OBJ_FLAG_SCROLLABLE);
    comp_node_dragging = false;
}

// 拖动过程回调
void comp_node_drag_cb(lv_event_t *e) {
    Component *node = (Component *)lv_event_get_user_data(e);
    if (!node || !comp_node_dragging) return;
    
    // 获取触摸位置
    lv_indev_t *indev = lv_event_get_indev(e);
	  lv_point_t point;
    lv_indev_get_point(indev, &point);
    if (indev && !link_state) {
        // 计算新位置（使用独立拖动追踪变量，不影响长按检测）
        int new_x = node->x + (point.x - comp_drag_prev_touch_x);
        int new_y = node->y + (point.y - comp_drag_prev_touch_y);
        
        // 更新节点位置
        node->x = new_x;
        node->y = new_y;
        lv_obj_set_pos(node->obj, new_x - lv_obj_get_width(node->obj)/2, new_y - lv_obj_get_height(node->obj)/2);
        
        // 更新拖动起点
        comp_drag_start_x = new_x;
        comp_drag_start_y = new_y;
			
			  // 更新拖动触摸追踪位置（不影响comp_drag_touch_start_x/y）
			  comp_drag_prev_touch_x = point.x;
			  comp_drag_prev_touch_y = point.y;
        
        // 更新节点连接，实现连线时刻更新
        update_connections(node);
    }else if(indev && link_state){
			  draw_connection_line(comp_drag_start_x, comp_drag_start_y, node->x + (point.x - comp_drag_prev_touch_x), node->y + (point.y - comp_drag_prev_touch_y));
		}
}

// 绘制连线
lv_point_t points_overview[2];
lv_obj_t *line_overview = NULL;
void draw_connection_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2){
	  static lv_style_t line_style;
	  static int style_init = 0;
    if (!style_init) {
        lv_style_init(&line_style);
        lv_style_set_line_width(&line_style, 2);
        lv_style_set_line_color(&line_style, lv_color_hex(0x000000));
        style_init = 1;
    }
		if(line_overview != NULL) {
        lv_obj_del(line_overview);
        line_overview = NULL;
    }
	  line_overview = lv_line_create(structure_content);
	  points_overview[0].x = x1;
    points_overview[0].y = y1;
    points_overview[1].x = x2;
    points_overview[1].y = y2;
	  lv_line_set_points(line_overview, points_overview, 2);
		lv_obj_add_style(line_overview, &line_style, 0);
		lv_obj_set_style_line_width(line_overview, 2, 0);
}

void clear_connection_line(){
	  if(line_overview != NULL) {
        lv_obj_del(line_overview);
        line_overview = NULL;
    }
		return;
}
// 更新连线位置
// 更新连线位置（含中点标签同步）
void update_connections(Component *comp) {
    for (Connection *now = comp->head; now != NULL; now = now->next) {
        now->points[0].x = comp->x;
        now->points[0].y = comp->y;
        lv_line_set_points(now->line, now->points, 2);

        // 同步更新反向端端点
        Connection *now_inv = now->inv;
        if (now_inv) {
            now_inv->points[1].x = comp->x;
            now_inv->points[1].y = comp->y;
        }

        // 更新正向标签位置和角度
        if (now->label) {
            int mid_x = (now->points[0].x + now->points[1].x) / 2;
            int mid_y = (now->points[0].y + now->points[1].y) / 2;
            lv_obj_set_pos(now->label, mid_x - lv_obj_get_width(now->label) / 2, mid_y - lv_obj_get_height(now->label) / 2);
        }

    }
}
void delete_component(Component *comp) {
    if (!comp) return;
    
    // 先删除该组件所有关联连线
    for (Connection *now = comp->head; now != NULL;) {
        Connection *next = now->next;
        Connection *now_inv = now->inv;

        // 删除连线对象（正反向共享同一个line，只删一次）
        if (now->line) {
            lv_obj_del_async(now->line);
            now->line = NULL;
					  now_inv->line = NULL;
        }
        if (now->label) {
            lv_obj_del_async(now->label);
            now->label = NULL;
					  now_inv->label = NULL;
        }

        // 从对方组件的链表中移除反向连接
        if (now_inv) {
            if (now_inv->last != NULL) {
                now_inv->last->next = now_inv->next;
            } else if (now->to) {
                now->to->head = now_inv->next;
            }
            if (now_inv->next != NULL) {
                now_inv->next->last = now_inv->last;
            }
            sdram_free(now_inv);
        }

        sdram_free(now);
        now = next;
    }

    // 从组件管理列表移除
    int idx = -1;
    for (int i = 0; i < component_count; i++) {
        if (components[i] == comp) {
            idx = i;
            break;
        }
    }
    
    if (idx >= 0) {
        for (int i = idx; i < component_count - 1; i++) {
            components[i] = components[i + 1];
        }
        components[component_count - 1] = NULL;
        component_count--;
    }
    
    // 取消选中
    if (selected_component == comp) {
        selected_component = NULL;
    }
    
    // 异步删除LVGL对象
    if (comp->obj) {
        lv_obj_del_async(comp->obj);
    }
    
    // 释放内存
    sdram_free(comp);
}

// 选中组件
void select_component(Component *comp) {
    // 取消之前选中的组件
    if (selected_component && selected_component->obj) {
        lv_obj_set_style_border_color(selected_component->obj, lv_color_hex(0x000000), 0);
    }
    
    selected_component = comp;
    
    if (comp && comp->obj) {
        lv_obj_set_style_border_color(comp->obj, lv_color_hex(0x0000FF), 0);
    }
}

// 取消选中
void deselect_component(void) {
    select_component(NULL);
}

// 清空画布
void clear_canvas(void) {
    // 先删除所有连线对象和Connection结构体
    // 直接从connections数组清理，避免链表逐组件删除时的use-after-free
    for (int i = 0; i < connection_count; i++) {
        if (connections[i]) {
            if (connections[i]->line) {
                lv_obj_del_async(connections[i]->line);
            }
            if (connections[i]->label) {
                lv_obj_del_async(connections[i]->label);
            }
            if (connections[i]->inv) {
                sdram_free(connections[i]->inv);
            }
            sdram_free(connections[i]);
            connections[i] = NULL;
        }
    }
    connection_count = 0;

    // 再删除所有组件LVGL对象和Component结构体
    for (int i = 0; i < component_count; i++) {
        if (components[i]) {
            if (components[i]->obj) {
                lv_obj_del_async(components[i]->obj);
            }
            sdram_free(components[i]);
            components[i] = NULL;
        }
    }
    component_count = 0;

    // 删除所有图片
    for (int i = 0; i < MAX_STRUCT_IMAGES; i++) {
        if (struct_image_objects[i]) {
            lv_obj_del_async(struct_image_objects[i]);
            struct_image_objects[i] = NULL;
        }
        if (struct_image_buffers[i]) {
            sdram_free(struct_image_buffers[i]);
            struct_image_buffers[i] = NULL;
        }
        if (struct_image_structs[i]) {
            sdram_free(struct_image_structs[i]);
            struct_image_structs[i] = NULL;
        }
        struct_image_filenames[i][0] = '\0';
    }

    struct_image_slot = 0;
    selected_component = NULL;
}

// 调整组件大小（根据标签文字自适应）
void adjust_component_size(Component *comp) {
    if (!comp || !comp->label) return;
    
    // 获取标签文本
    const char *text = lv_label_get_text(comp->label);
    if (!text) return;
    
    // 使用LVGL文本测量功能获取精确尺寸
    lv_point_t size;
    lv_txt_get_size(&size, text, &chinese_font_24, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    int text_width = size.x;
    int text_height = size.y;
    
    // 计算组件新尺寸（加上边距）
    int new_width = text_width + 30;  // 左右各留15px边距
    int new_height = text_height + 20; // 上下各留10px边距
    
    // 设置最小尺寸
    if (new_width < 100) new_width = 100;
    if (new_height < 50) new_height = 50;
    
    // 圆形组件保持宽高相等
    if (comp->type == COMPONENT_CIRCLE) {
        int max_dim = (new_width > new_height) ? new_width : new_height;
        new_width = max_dim;
        new_height = max_dim;
    }
    
    // 更新组件尺寸
    comp->width = new_width;
    comp->height = new_height;
    lv_obj_set_size(comp->obj, new_width, new_height);
    
    // 重新定位组件（保持中心点不变）
    lv_obj_set_pos(comp->obj, comp->x - new_width/2, comp->y - new_height/2);
    
    // 重新居中标签
    if (comp->label) {
        lv_obj_center(comp->label);
    }
    
    // 更新连线位置
    update_connections(comp);
}

// 清空画布回调
void clear_canvas_cb(lv_event_t *e) {
    clear_canvas();
}

// BMP头结构定义
typedef struct {
    uint16_t type;           // BM标识
    uint32_t size;           // 文件大小
    uint16_t reserved1;      // 保留
    uint16_t reserved2;      // 保留
    uint32_t offset;         // 数据偏移
    uint32_t header_size;   // 信息头大小
    int32_t width;          // 宽度
    int32_t height;         // 高度（正数表示从上到下）
    uint16_t planes;         // 颜色平面数
    uint16_t bit_count;      // 每像素位数
    uint32_t compression;    // 压缩方式
    uint32_t image_size;     // 图像数据大小
    int32_t x_pels_per_meter; // 水平分辨率
    int32_t y_pels_per_meter; // 垂直分辨率
    uint32_t colors_used;    // 使用的颜色数
    uint32_t colors_important; // 重要颜色数
    uint32_t mask_r;
    uint32_t mask_g;
    uint32_t mask_b;
} BMPInfoHeader_nopack;

// 导出按钮回调
void export_btn_cb(lv_event_t *e) {
    // 防护检查
    if (!safety_check_operation(ZONE_STRUCTURE)) return;
    safety_start_operation();
    
    if (!structure_content) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "结构框图容器不存在", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        safety_end_operation();
        return;
    }

    // 获取画布尺寸
    int32_t width = lv_obj_get_width(structure_content);
    int32_t height = lv_obj_get_height(structure_content);

    // 检查尺寸是否合理
    if (width <= 0 || height <= 0 || width > 1024 || height > 600) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "画布尺寸无效", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        safety_end_operation();
        return;
    }

    // 计算BMP文件大小 - 使用标准16位RGB格式（2字节每像素）
    int32_t row_size = (width * 2 + 3) & ~3;  // 每行字节数（4字节对齐）
    uint32_t image_size = row_size * height;
    uint32_t file_size = sizeof(BMPInfoHeader_nopack) + image_size;

    // 检查内存是否足够
    if (file_size > 4 * 1024 * 1024) {  // 限制为4MB
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "文件过大", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        safety_end_operation();
        return;
    }

    // 分配BMP缓冲区
    uint8_t *bmp_buffer_nopack = (uint8_t *)sdram_malloc(file_size);
    uint8_t *bmp_buffer = (uint8_t *)sdram_malloc(file_size);
    if (!bmp_buffer) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "内存分配失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        safety_end_operation();
        return;
    }

    // 填充BMP文件头
    BMPInfoHeader_nopack *file_header_nopack = (BMPInfoHeader_nopack *)bmp_buffer_nopack;
    file_header_nopack->type = 0x4D42;  // BM
    file_header_nopack->size = file_size;
    file_header_nopack->reserved1 = 0;
    file_header_nopack->reserved2 = 0;
    file_header_nopack->offset = sizeof(BMPInfoHeader_nopack);
    file_header_nopack->header_size = 40;
    file_header_nopack->width = width;
    file_header_nopack->height = -height;  // 正数表示从下到上，但我们在后续处理中会从上到下
    file_header_nopack->planes = 1;
    file_header_nopack->bit_count = 16;
    file_header_nopack->compression = 3;
    file_header_nopack->image_size = image_size;
    file_header_nopack->x_pels_per_meter = 0;
    file_header_nopack->y_pels_per_meter = 0;
    file_header_nopack->colors_used = 0;
    file_header_nopack->colors_important = 0;
    file_header_nopack->mask_r = 0xf800;
    file_header_nopack->mask_g = 0x07e0;
    file_header_nopack->mask_b = 0x001f;

    // 临时设置画布背景为白色（用于导出）
    lv_obj_set_style_bg_color(structure_content, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(structure_content, LV_OPA_COVER, 0);
    
    uint32_t snapshot_buf_size = lv_snapshot_buf_size_needed(structure_content, LV_IMG_CF_TRUE_COLOR);
    uint8_t *snapshot_buf_nopack = bmp_buffer_nopack + sizeof(BMPInfoHeader_nopack);
    lv_img_dsc_t snapshot;
    lv_res_t res = lv_snapshot_take_to_buf(structure_content, LV_IMG_CF_TRUE_COLOR, &snapshot, snapshot_buf_nopack, snapshot_buf_size);
    
    // 恢复画布背景为透明
    lv_obj_set_style_bg_opa(structure_content, 0, 0);
    if (res != LV_RES_OK) {
        sdram_free(bmp_buffer_nopack);
        sdram_free(bmp_buffer);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "截取画布失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        safety_end_operation();
        return;
    }

    memcpy(bmp_buffer, bmp_buffer_nopack, 2);
    for(int i = 2; i <= 64; i += 2){
        memcpy(bmp_buffer + i, bmp_buffer_nopack + i + 2, 2);
    }
    memcpy(bmp_buffer + sizeof(BMPInfoHeader_nopack), bmp_buffer_nopack + sizeof(BMPInfoHeader_nopack), image_size);

    // 获取当前时间戳
    uint32_t timestamp = lv_tick_get();

    // 生成文件名（使用时间戳）
    char filename[64];
    sprintf(filename, "0:/结构_%d.bmp", timestamp);

    // 写入文件
    FIL file;
    FRESULT fres = f_open(&file, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (fres != FR_OK) {
        sdram_free(bmp_buffer_nopack);
        sdram_free(bmp_buffer);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "无法创建文件", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        safety_end_operation();
        return;
    }

    UINT bytes_written;
    fres = f_write(&file, bmp_buffer, file_size, &bytes_written);
    f_close(&file);

    // 释放内存
    sdram_free(bmp_buffer_nopack);
    sdram_free(bmp_buffer);

    // 显示成功消息
    char msg[128];
    sprintf(msg, "导出成功：%s", filename);
    lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "成功", msg, NULL, true);
    lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
    lv_obj_center(msg_box);
    
    safety_end_operation();
}

// 打开按钮回调
void open_btn_cb(lv_event_t *e) {
    lv_obj_t *file_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(file_dialog, 800, 600);
    lv_obj_center(file_dialog);
    lv_obj_set_style_bg_color(file_dialog, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(file_dialog, 2, 0);
    lv_obj_set_style_border_color(file_dialog, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(file_dialog, 10, 0);
    
    lv_obj_t *title = lv_label_create(file_dialog);
    lv_label_set_text(title, "选择结构文件");
    lv_obj_set_style_text_font(title, &chinese_font_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    lv_obj_t *list = lv_list_create(file_dialog);
    lv_obj_set_size(list, 760, 400);
    lv_obj_align(list, LV_ALIGN_CENTER, 0, 0);
    
    DIR dir;
    FILINFO fno;
    FRESULT res;
    
    res = f_opendir(&dir, "0:/");
    if (res == FR_OK) {
        while (1) {
            res = f_readdir(&dir, &fno);
            if (res != FR_OK || fno.fname[0] == 0) break;
            
            if (!(fno.fattrib & AM_DIR)) {
                int len = strlen(fno.fname);
                if (len > 7 && strcasecmp(&fno.fname[len - 7], ".struct") == 0) {
                    lv_obj_t *item = lv_list_add_btn(list, NULL, fno.fname);
                    char *fname_copy = (char *)sdram_malloc(strlen(fno.fname) + 1);
                    if (fname_copy) {
                        strcpy(fname_copy, fno.fname);
                        lv_obj_add_event_cb(item, struct_file_select_cb, LV_EVENT_CLICKED, fname_copy);
                    }
                }
            }
        }
        f_closedir(&dir);
    }
    
    lv_obj_t *cancel_btn = lv_btn_create(file_dialog);
    lv_obj_set_size(cancel_btn, 150, 60);
    lv_obj_align(cancel_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_t *cancel_label = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_label, "取消");
    lv_obj_set_style_text_font(cancel_label, &chinese_font_24, 0);
    lv_obj_center(cancel_label);
    lv_obj_add_event_cb(cancel_btn, struct_cancel_btn_cb, LV_EVENT_CLICKED, file_dialog);
}

// 结构框图文件选择回调
void struct_file_select_cb(lv_event_t *e) {
    const char *filename = (const char *)lv_event_get_user_data(e);

    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *file_dialog = NULL;
    if (btn) {
        file_dialog = lv_obj_get_parent(btn);
        if (file_dialog) {
            file_dialog = lv_obj_get_parent(file_dialog);
        }
    }

    char filepath[256];
    snprintf(filepath, sizeof(filepath), "0:/%s", filename);

    clear_canvas();

    FIL file;
    FRESULT fres = f_open(&file, filepath, FA_READ);
    if (fres != FR_OK) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "无法打开文件", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        if (filename) sdram_free((void *)filename);
        return;
    }

    StructFileHeader header;
    UINT bytes_read;
    f_read(&file, &header, sizeof(StructFileHeader), &bytes_read);

    bool is_v1 = (header.version == 1);
    uint16_t img_count = is_v1 ? 0 : header.image_count;
    size_t conn_data_size = is_v1 ? (sizeof(StructConnectionData) - 64) : sizeof(StructConnectionData);

    if (header.magic != 0x53545255 || (header.version != 1 && header.version != 2)) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "文件格式无效", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        f_close(&file);
        if (filename) sdram_free((void *)filename);
        return;
    }

    component_id_counter = 0;
    Component *component_map[MAX_COMPONENTS];
    int map_count = 0;

    for (uint32_t i = 0; i < header.component_count; i++) {
        StructComponentData comp_data;
        f_read(&file, &comp_data, sizeof(StructComponentData), &bytes_read);

        Component *comp = create_component(comp_data.type, comp_data.x, comp_data.y, comp_data.text);
        if (comp && map_count < MAX_COMPONENTS) {
            component_map[map_count++] = comp;
        }
    }

    // 重建连线（含标签文本恢复）
    for (uint32_t i = 0; i < header.connection_count; i++) {
        StructConnectionData conn_data;
        memset(&conn_data, 0, sizeof(StructConnectionData));
        f_read(&file, &conn_data, conn_data_size, &bytes_read);

        if (conn_data.start_id >= 0 && conn_data.start_id < map_count &&
            conn_data.end_id >= 0 && conn_data.end_id < map_count) {
            Component *start = component_map[conn_data.start_id];
            Component *end = component_map[conn_data.end_id];
            if (start && end && start != end) {
                add_connection(start, end);
                // 恢复最后添加的连线的标签文本
                if (!is_v1 && conn_data.label_text[0] != '\0' && connection_count > 0) {
                    Connection *last_conn = connections[connection_count - 1];
                    if (last_conn && last_conn->label) {
                        lv_label_set_text(last_conn->label, conn_data.label_text);
                    }
                }
            }
        }
    }

    // 重建图片
    for (uint32_t i = 0; i < img_count; i++) {
        int32_t ix, iy;
        uint16_t fn_len;
        f_read(&file, &ix, sizeof(int32_t), NULL);
        f_read(&file, &iy, sizeof(int32_t), NULL);
        f_read(&file, &fn_len, sizeof(uint16_t), NULL);
        if (fn_len == 0 || fn_len > 256) continue;

        char img_fn[256];
        f_read(&file, img_fn, fn_len, &bytes_read);
        if (bytes_read != fn_len) continue;

        // 查找空槽
        int slot = -1;
        for (int s = 0; s < MAX_STRUCT_IMAGES; s++) {
            if (struct_image_buffers[s] == NULL) { slot = s; break; }
        }
        if (slot < 0) continue;

        char img_path[256];
        snprintf(img_path, sizeof(img_path), "0:/%s", img_fn);

        FIL img_f;
        if (f_open(&img_f, img_path, FA_READ) != FR_OK) continue;
        FSIZE_t fs = f_size(&img_f);
        if (fs < 4) { f_close(&img_f); continue; }

        uint8_t ih[4];
        f_read(&img_f, ih, 4, &bytes_read);
        uint32_t hn = ih[0] | (ih[1] << 8) | (ih[2] << 16) | (ih[3] << 24);
        uint16_t w = (hn >> 10) & 0x7FF;
        uint16_t h = (hn >> 21) & 0x7FF;
        uint32_t ds = (uint32_t)w * h * 3;
        uint32_t ts = ds + 4;
        if (fs < ts) { f_close(&img_f); continue; }

        struct_image_buffers[slot] = (uint8_t *)sdram_malloc(ts);
        if (!struct_image_buffers[slot]) { f_close(&img_f); continue; }
        // 回退文件指针到头位置，确保读到完整的文件数据（头+像素）
        f_lseek(&img_f, 0);
        f_read(&img_f, struct_image_buffers[slot], ts, &bytes_read);
        f_close(&img_f);

        strncpy(struct_image_filenames[slot], img_fn, 255);
        struct_image_filenames[slot][255] = '\0';

        struct_image_structs[slot] = (lv_img_dsc_t *)sdram_malloc(sizeof(lv_img_dsc_t));
        if (!struct_image_structs[slot]) {
            sdram_free(struct_image_buffers[slot]);
            struct_image_buffers[slot] = NULL;
            continue;
        }
        struct_image_structs[slot]->header.always_zero = 0;
        struct_image_structs[slot]->header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
        struct_image_structs[slot]->header.w = w;
        struct_image_structs[slot]->header.h = h;
        struct_image_structs[slot]->header.reserved = 0;
        struct_image_structs[slot]->data_size = ds;
        struct_image_structs[slot]->data = struct_image_buffers[slot] + 4;

        lv_obj_t *img_obj = lv_img_create(structure_content);
        lv_img_set_src(img_obj, struct_image_structs[slot]);
        lv_obj_set_size(img_obj, w, h);
        lv_obj_set_pos(img_obj, ix, iy);
        lv_obj_set_style_opa(img_obj, LV_OPA_COVER, 0);
        lv_obj_add_flag(img_obj, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(img_obj, LV_OBJ_FLAG_ADV_HITTEST);
        lv_obj_add_event_cb(img_obj, struct_image_drag_start_cb, LV_EVENT_PRESSED, img_obj);
        lv_obj_add_event_cb(img_obj, struct_image_drag_cb, LV_EVENT_PRESSING, img_obj);
        lv_obj_add_event_cb(img_obj, struct_image_drag_end_cb, LV_EVENT_RELEASED, img_obj);
        lv_obj_add_event_cb(img_obj, struct_image_long_press_cb, LV_EVENT_LONG_PRESSED, img_obj);
        lv_obj_set_user_data(img_obj, struct_image_structs[slot]);
        lv_obj_move_to_index(img_obj, 0);
        struct_image_objects[slot] = img_obj;
    }

    f_close(&file);

    if (file_dialog) {
        lv_obj_del_async(file_dialog);
    }

    if (filename) sdram_free((void *)filename);

    lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "成功", "文件已打开", NULL, true);
    lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
    lv_obj_center(msg_box);
}

// 结构框图取消按钮回调
void struct_cancel_btn_cb(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e);
    if (btn) {
        lv_obj_t *parent = lv_obj_get_parent(btn);
        if (parent) {
            lv_obj_del_async(parent);
        }
    }
}

// 保存按钮回调
// 保存按钮回调（保存组件、连线、标签、图片）
void save_btn_cb(lv_event_t *e) {
    if (component_count == 0) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "提示", "没有内容可保存", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    uint32_t timestamp = lv_tick_get();
    char filename[64];
    sprintf(filename, "0:/结构_%08lu.struct", timestamp);

    FIL file;
    FRESULT res = f_open(&file, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "无法创建文件", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    // 统计图片数量
    uint16_t img_count = 0;
    for (int i = 0; i < MAX_STRUCT_IMAGES; i++) {
        if (struct_image_buffers[i] != NULL && struct_image_objects[i] != NULL) img_count++;
    }

    StructFileHeader header;
    header.magic = 0x53545255; // "STRU"
    header.version = 2;
    header.component_count = component_count;
    header.connection_count = connection_count;
    header.image_count = img_count;
    f_write(&file, &header, sizeof(StructFileHeader), NULL);

    // 保存组件
    for (int i = 0; i < component_count; i++) {
        Component *comp = components[i];
        if (comp) {
            StructComponentData cd;
            cd.id = i;
            cd.type = comp->type;
            cd.x = comp->x;
            cd.y = comp->y;
            cd.width = comp->width;
            cd.height = comp->height;
            memset(cd.text, 0, 64);
            if (comp->label) {
                strncpy(cd.text, lv_label_get_text(comp->label), 63);
            }
            f_write(&file, &cd, sizeof(StructComponentData), NULL);
        }
    }

    // 保存连线（含标签文本）
    for (int i = 0; i < connection_count; i++) {
        Connection *conn = connections[i];
        if (conn) {
            StructConnectionData cnd;
            cnd.start_id = -1;
            cnd.end_id = -1;
            memset(cnd.label_text, 0, 64);
            // 查找起止组件的索引
            for (int j = 0; j < component_count; j++) {
                if (components[j] == conn->to) {
                    cnd.end_id = j;
                }
                // start_id 通过 inv 反向查找
                if (conn->inv && components[j] == conn->inv->to) {
                    cnd.start_id = j;
                }
            }
            // 保存标签文本
            if (conn->label && lv_label_get_text(conn->label)) {
                strncpy(cnd.label_text, lv_label_get_text(conn->label), 63);
            }
            f_write(&file, &cnd, sizeof(StructConnectionData), NULL);
        }
    }

    // 保存图片信息
    for (int i = 0; i < MAX_STRUCT_IMAGES; i++) {
        if (struct_image_buffers[i] != NULL && struct_image_objects[i] != NULL && struct_image_filenames[i][0] != '\0') {
            int32_t ix = lv_obj_get_x(struct_image_objects[i]);
            int32_t iy = lv_obj_get_y(struct_image_objects[i]);
            uint16_t fn_len = strlen(struct_image_filenames[i]) + 1;
            f_write(&file, &ix, sizeof(int32_t), NULL);
            f_write(&file, &iy, sizeof(int32_t), NULL);
            f_write(&file, &fn_len, sizeof(uint16_t), NULL);
            f_write(&file, struct_image_filenames[i], fn_len, NULL);
        }
    }

    f_close(&file);

    char msg[128];
    sprintf(msg, "保存成功：%s", filename);
    lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "成功", msg, NULL, true);
    lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
    lv_obj_center(msg_box);
}

// 组件点击事件回调
void component_event_cb(lv_event_t *e) {
    Component *comp = (Component *)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);
	
    
    if (!comp) return;
    
    static uint32_t comp_press_start_time = 0;
    static int comp_start_x = 0;
    static int comp_start_y = 0;
    static uint8_t comp_long_press_triggered = 0;
    if (code == LV_EVENT_PRESSED) {
        // 记录按下时间
        comp_press_start_time = lv_tick_get();
        comp_long_press_triggered = 0;
        select_component(comp);
        
        // 记录拖动起始位置
        comp_start_x = comp->x;
        comp_start_y = comp->y;
        
        // 记录触摸起始位置（用于长按检测）
        lv_indev_t *indev = lv_event_get_indev(e);
        if (indev) {
            lv_point_t point;
            lv_indev_get_point(indev, &point);
            comp_drag_touch_start_x = point.x;
            comp_drag_touch_start_y = point.y;
        }
			
			 
    }
		if (code == LV_EVENT_LONG_PRESSED) {
			  // 长按检测：检查是否没有明显移动
			  lv_indev_t *indev = lv_event_get_indev(e);
			  if (indev && !link_state && !comp_long_press_triggered) {
				    lv_point_t point;
				    lv_indev_get_point(indev, &point);
				    int move_x = abs(point.x - comp_drag_touch_start_x);
				    int move_y = abs(point.y - comp_drag_touch_start_y);
				    if (move_x <= 10 && move_y <= 10) {
					      component_long_press_cb(e);
					      comp_long_press_triggered = 1;
				    }
			  }
        
    }
		if (code == LV_EVENT_CLICKED) {
			  uint32_t current_time = lv_tick_get();
			
			  if(current_time - comp_press_start_time > 400){
					  return;
				}
				if(delta(comp->x, comp_start_x) > 10 || delta(comp->y, comp_start_y) > 10){
					  return;
				}
				
				
        
        // 双击检测逻辑
        // 如果点击的是不同的组件，重置计数
        static Component *last_clicked_comp = NULL;
        if (comp != last_clicked_comp) {
            component_click_count = 0;
            last_clicked_comp = comp;
        }

        ++component_click_count;
        // 防止计数溢出（限制最大为2）
        if (component_click_count > 2) component_click_count = 1;
        
        if (component_click_count >= 2) {
            // 双击事件 - 编辑文本
                if (!link_state) {
                    // 检查组件和标签是否有效
                    if (!comp || !comp->label) {
                        return;
                    }
                    
                    // 获取当前屏幕
                    lv_obj_t *current_screen = lv_scr_act();
                    if (!current_screen) {
                        return;
                    }
                    
                    // 保存正在编辑的组件
                    editing_component = comp;
                    
                    // 创建文本框（只创建一次）
                    if (!editing_textarea) {
                        editing_textarea = lv_textarea_create(structure_content);
                        if (!editing_textarea) {
                            return;
                        }
                        // 允许多行输入
                        lv_textarea_set_one_line(editing_textarea, false);
                        // 添加文本变化事件监听
                        lv_obj_add_event_cb(editing_textarea, textarea_value_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);
                    }
                    
                    // 设置文本框大小：固定在屏幕上半部分中心，宽400
                    lv_obj_set_size(editing_textarea, 400, 60);
                    int screen_w = lv_obj_get_width(current_screen);
                    lv_obj_set_pos(editing_textarea, (screen_w - 400) / 2, 30);
                    
                    // 设置文本框内容
                    const char *label_text = lv_label_get_text(comp->label);
                    if (label_text) {
                        lv_textarea_set_text(editing_textarea, label_text);
                    } else {
                        lv_textarea_set_text(editing_textarea, "");
                    }
                    
                    // 将文本框移动到当前屏幕
                    if (lv_obj_get_parent(editing_textarea) != structure_screen) {
                        lv_obj_set_parent(editing_textarea, structure_screen);
                    }
                    
                    // 设置字体
                    lv_obj_set_style_text_font(editing_textarea, &chinese_font_24, 0);
                    
                    // 显示文本框
                    lv_obj_clear_flag(editing_textarea, LV_OBJ_FLAG_HIDDEN);
                    
                    
                    lv_keyboard_set_textarea(structure_keyboard, editing_textarea);
										lv_obj_clear_flag(structure_keyboard, LV_OBJ_FLAG_HIDDEN);
                    // 显示中文输入法
                    lv_obj_clear_flag(structure_pinyin_ime, LV_OBJ_FLAG_HIDDEN);

                    // 聚焦文本框
                    lv_obj_add_state(editing_textarea, LV_STATE_FOCUSED);
                    
                    // 重置计数+定时器
                    component_click_count = 0;
                    if (component_timer_click) {
                        lv_timer_del(component_timer_click);
                        component_timer_click = NULL;
                    }
                }
        } else if(component_click_count == 1) {
            // 空指针校验后创建定时器
            if (component_timer_click) {
                lv_timer_del(component_timer_click);
            }
            component_timer_click = lv_timer_create(component_timer_click_event, 300, comp); // 缩短双击检测时间
        }
        comp_long_press_triggered = 0;
    }
}

// 获取当前触摸位置对应的Component对象的obj
Component *find_touch_component(lv_point_t point){
	  uint16_t cnt = lv_obj_get_child_cnt(structure_content);
    // 获取 structure_content 的滚动偏移量
    lv_coord_t scroll_x = lv_obj_get_scroll_x(structure_content);
    lv_coord_t scroll_y = lv_obj_get_scroll_y(structure_content);
    for (uint16_t i = 0; i < cnt; i++) {
        lv_obj_t *child = lv_obj_get_child(structure_content, i);
        // 跳过非 Component 类型的子对象（只有 Component 的 obj 设置了 user_data）
        void *ud = lv_obj_get_user_data(child);
        if (!ud) continue;
        // 跳过图片对象
        int is_img = 0;
        for (int j = 0; j < MAX_STRUCT_IMAGES; j++) {
            if (struct_image_objects[j] == child) { is_img = 1; break; }
        }
        if (is_img) continue;
        uint16_t x1 = lv_obj_get_x(child) + 120 - scroll_x;
			  uint16_t y1 = lv_obj_get_y(child) + 60 - scroll_y;
			  uint16_t x2 = x1 + lv_obj_get_width(child);
			  uint16_t y2 = y1 + lv_obj_get_height(child);
			  if(point.x >= x1 - 30 && point.x <= x2 + 30 && point.y >= y1 - 30 && point.y <= y2 + 30){
					  return (Component *)ud;
				}
    }
		return NULL;
}

// 结构框图连线标签双击回调
// 连线标签单击超时回调
static void struct_line_label_timer_cb(lv_timer_t *t) {
    struct_line_label_click_count = 0;
    struct_line_label_click_timer = NULL;
    lv_timer_del(t);
}

static void struct_line_label_click_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    Connection *conn = (Connection *)lv_event_get_user_data(e);
    if (!conn) return;

    if (code == LV_EVENT_CLICKED) {
        // 防止重复进入编辑状态
        if (editing_line_label_conn && editing_line_label_conn == conn) return;

        // 如果点击的是不同的连线标签，重置计数
        static Connection *last_clicked_conn = NULL;
        if (conn != last_clicked_conn) {
            struct_line_label_click_count = 0;
            last_clicked_conn = conn;
        }

        struct_line_label_click_count++;
        if (struct_line_label_click_count == 1) {
            if (struct_line_label_click_timer) lv_timer_del(struct_line_label_click_timer);
            struct_line_label_click_timer = lv_timer_create(struct_line_label_timer_cb, 300, NULL);
        } else if (struct_line_label_click_count >= 2) {
            struct_line_label_click_count = 0;
            if (struct_line_label_click_timer) {
                lv_timer_del(struct_line_label_click_timer);
                struct_line_label_click_timer = NULL;
            }

            if (!conn->label) return;

            editing_line_label = conn->label;
            editing_line_label_conn = conn;

            lv_obj_t *current_screen = lv_scr_act();
            if (!editing_textarea) {
                editing_textarea = lv_textarea_create(current_screen);
            }
            // 移除之前可能附加的组件编辑事件回调
            lv_obj_clear_flag(editing_textarea, LV_OBJ_FLAG_HIDDEN);
            // 文本框固定在屏幕上半部分中心，宽400
            lv_obj_set_size(editing_textarea, 400, 50);
            int screen_w = lv_obj_get_width(current_screen);
            lv_obj_set_pos(editing_textarea, (screen_w - 400) / 2, 30);
						if (lv_obj_get_parent(editing_textarea) != current_screen) {
                lv_obj_set_parent(editing_textarea, current_screen);
            }

            lv_textarea_set_text(editing_textarea, lv_label_get_text(conn->label));
            lv_obj_set_style_text_font(editing_textarea, &chinese_font_24, 0);
            lv_obj_set_parent(editing_textarea, current_screen);

            if (!structure_pinyin_ime) {
                structure_pinyin_ime = lv_ime_pinyin_create(current_screen);
                lv_obj_set_style_text_font(structure_pinyin_ime, &chinese_font_24, 0);
            }
            if (lv_obj_get_parent(structure_pinyin_ime) != current_screen) {
                lv_obj_set_parent(structure_pinyin_ime, current_screen);
            }
            /*if (global_keyboard) {
                if (lv_obj_get_parent(global_keyboard) != current_screen) {
                    lv_obj_set_parent(global_keyboard, current_screen);
                    lv_ime_pinyin_set_keyboard(structure_pinyin_ime, global_keyboard);
                }
            }*/
						lv_keyboard_set_textarea(structure_keyboard, editing_textarea);
            lv_obj_clear_flag(structure_keyboard, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(structure_pinyin_ime, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_state(editing_textarea, LV_STATE_FOCUSED);
        }
    }
}

// 结构框图连线标签删除按钮回调
static void struct_line_delete_btn_cb(lv_event_t *e) {
    Connection *c = (Connection *)lv_event_get_user_data(e);
    if (!c) return;
    // 从 connections 数组中移除
    for (int i = 0; i < connection_count; i++) {
        if (connections[i] == c) {
            for (int j = i; j < connection_count - 1; j++) {
                connections[j] = connections[j + 1];
            }
            connection_count--;
            break;
        }
    }
    // 删除连线和标签
    if (c->line) { lv_obj_del_async(c->line); c->line = NULL; }
    if (c->label) { lv_obj_del_async(c->label); c->label = NULL; }
    // 处理反向连接
    if (c->inv) {
        // 从对方组件的链表中移除反向连接
        Connection *inv = c->inv;
        if (inv->last) inv->last->next = inv->next;
        else if (c->to) c->to->head = inv->next;
        if (inv->next) inv->next->last = inv->last;
        // 从 connections 数组中移除反向连接
        for (int i = 0; i < connection_count; i++) {
            if (connections[i] == inv) {
                for (int j = i; j < connection_count - 1; j++) {
                    connections[j] = connections[j + 1];
                }
                connection_count--;
                break;
            }
        }
        sdram_free(inv);
    }
    // 从始发组件的链表中移除
    // 遍历所有组件找到连接所属的组件
    for (int i = 0; i < component_count; i++) {
        Component *comp = components[i];
        if (comp && comp->head) {
            Connection *prev = NULL;
            for (Connection *cur = comp->head; cur; prev = cur, cur = cur->next) {
                if (cur == c) {
                    if (prev) prev->next = cur->next;
                    else comp->head = cur->next;
                    goto found_start;
                }
            }
        }
    }
found_start:
    sdram_free(c);
    // 删除菜单容器
    lv_obj_t *btn = lv_event_get_target(e);
    if (btn) { lv_obj_t *p = lv_obj_get_parent(btn); if (p) lv_obj_del_async(p); }
}

// 结构框图连线标签长按删除回调
static void struct_line_label_long_press_cb(lv_event_t *e) {
    Connection *conn = (Connection *)lv_event_get_user_data(e);
    if (!conn || !conn->label || !conn->line) return;
    
    int lx = lv_obj_get_x(conn->label);
    int ly = lv_obj_get_y(conn->label);
    
    lv_obj_t *container = lv_obj_create(structure_content);
    lv_obj_set_size(container, 330, 60);
    lv_obj_set_pos(container, lx - 165, ly - 80);
    lv_obj_set_style_bg_color(container, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(container, 2, 0);
    lv_obj_set_style_border_color(container, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(container, 10, 0);
    lv_obj_add_flag(container, LV_OBJ_FLAG_CLICKABLE);
    
    lv_obj_t *del_btn = lv_btn_create(container);
    lv_obj_set_size(del_btn, 140, 45);
    lv_obj_align(del_btn, LV_ALIGN_LEFT_MID, 15, 0);
    lv_obj_t *dl = lv_label_create(del_btn);
    lv_label_set_text(dl, "删除连线");
    lv_obj_set_style_text_font(dl, &chinese_font_24, 0);
    lv_obj_center(dl);
    lv_obj_add_event_cb(del_btn, struct_line_delete_btn_cb, LV_EVENT_CLICKED, conn);
    
    lv_obj_t *cancel_btn = lv_btn_create(container);
    lv_obj_set_size(cancel_btn, 140, 45);
    lv_obj_align(cancel_btn, LV_ALIGN_RIGHT_MID, -15, 0);
    lv_obj_t *cl = lv_label_create(cancel_btn);
    lv_label_set_text(cl, "取消");
    lv_obj_set_style_text_font(cl, &chinese_font_24, 0);
    lv_obj_center(cl);
    lv_obj_add_event_cb(cancel_btn, component_cancel_button_cb, LV_EVENT_CLICKED, NULL);
}

// 在连线中点创建文本标签
static lv_obj_t *create_line_label(lv_obj_t *parent, int x1, int y1, int x2, int y2) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, "...");
    int mid_x = (x1 + x2) / 2;
    int mid_y = (y1 + y2) / 2;
    lv_obj_set_pos(label, mid_x - lv_obj_get_width(label) / 2, mid_y - lv_obj_get_height(label) / 2);
    // 设置字体和文字颜色（确保中文文本正常显示）
    lv_obj_set_style_text_font(label, &chinese_font_24, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x000000), 0);
    lv_obj_add_flag(label, LV_OBJ_FLAG_CLICKABLE);
    return label;
}

// 添加两组件间连线（仅一条线 + 中点标签）
void add_connection(Component *start, Component *end) {
    static lv_style_t line_style;
    static int style_init = 0;
    if (!style_init) {
        lv_style_init(&line_style);
        lv_style_set_line_width(&line_style, 2);
        lv_style_set_line_color(&line_style, lv_color_hex(0x000000));
        style_init = 1;
    }

    lv_obj_t *line = lv_line_create(structure_content);
    lv_obj_add_style(line, &line_style, 0);
    lv_obj_set_style_line_width(line, 2, 0);

    lv_obj_t *label = create_line_label(structure_content, start->x, start->y, end->x, end->y);

    Connection *new_connection1 = (Connection *)sdram_malloc(sizeof(Connection));
    new_connection1->to = end;
    new_connection1->line = line;
    new_connection1->label = label;
    new_connection1->next = start->head;
    if (new_connection1->next) new_connection1->next->last = new_connection1;
    new_connection1->last = NULL;
    start->head = new_connection1;
    new_connection1->points[0].x = start->x;
    new_connection1->points[0].y = start->y;
    new_connection1->points[1].x = end->x;
    new_connection1->points[1].y = end->y;
    lv_line_set_points(new_connection1->line, new_connection1->points, 2);

    Connection *new_connection2 = (Connection *)sdram_malloc(sizeof(Connection));
    new_connection2->to = start;
    new_connection2->line = line;
    new_connection2->label = label;
    new_connection2->next = end->head;
    if (new_connection2->next) new_connection2->next->last = new_connection2;
    new_connection2->last = NULL;
    end->head = new_connection2;
    new_connection2->points[0].x = end->x;
    new_connection2->points[0].y = end->y;
    new_connection2->points[1].x = start->x;
    new_connection2->points[1].y = start->y;

    new_connection1->inv = new_connection2;
    new_connection2->inv = new_connection1;

    lv_obj_add_event_cb(label, struct_line_label_click_cb, LV_EVENT_CLICKED, new_connection1);
    lv_obj_add_event_cb(label, struct_line_label_long_press_cb, LV_EVENT_LONG_PRESSED, new_connection1);

    if (connection_count < MAX_CONNECTIONS) {
        connections[connection_count++] = new_connection1;
    }
}

// 组件长按回调
void component_long_press_cb(lv_event_t *e) {
    Component *comp = (Component *)lv_event_get_user_data(e);
    if (!comp || !comp->obj) return;

    lv_obj_t *container = lv_obj_create(structure_content);
    lv_obj_set_size(container, 390, 80);
    int cx = lv_obj_get_x(comp->obj), cy = lv_obj_get_y(comp->obj);
    lv_obj_set_x(container, cx + comp->width / 2 - 195);
    lv_obj_set_y(container, cy - 110);
    lv_obj_set_style_bg_color(container, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(container, 2, 0);
    lv_obj_set_style_border_color(container, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(container, 10, 0);
    lv_obj_add_flag(container, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *del_btn = lv_btn_create(container);
    lv_obj_set_size(del_btn, 150, 60);
    lv_obj_align(del_btn, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_t *dl = lv_label_create(del_btn);
    lv_label_set_text(dl, "删除组件");
    lv_obj_set_style_text_font(dl, &chinese_font_24, 0);
    lv_obj_center(dl);
    lv_obj_add_event_cb(del_btn, component_delete_button_cb, LV_EVENT_CLICKED, comp);

    lv_obj_t *cancel_btn = lv_btn_create(container);
    lv_obj_set_size(cancel_btn, 150, 60);
    lv_obj_align(cancel_btn, LV_ALIGN_RIGHT_MID, -20, 0);
    lv_obj_t *cl = lv_label_create(cancel_btn);
    lv_label_set_text(cl, "取消");
    lv_obj_set_style_text_font(cl, &chinese_font_24, 0);
    lv_obj_center(cl);
    lv_obj_add_event_cb(cancel_btn, component_cancel_button_cb, LV_EVENT_CLICKED, NULL);
}

// 组件删除按钮回调
void component_delete_button_cb(lv_event_t *e) {
    Component *comp = (Component *)lv_event_get_user_data(e);
    if (!comp) return;
    
    // 获取按钮和父容器
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *parent = NULL;
    if (btn) {
        parent = lv_obj_get_parent(btn);
    }
    
    // 删除组件
    delete_component(comp);
    
    // 延迟删除按钮容器，避免在事件处理中删除对象
    if (parent) {
        lv_obj_del_async(parent);
    }
}

// 组件取消按钮回调
void component_cancel_button_cb(lv_event_t *e) {
    // 删除所有按钮
    lv_obj_t *btn = lv_event_get_target(e);
    if (btn) {
        // 获取按钮的父对象
        lv_obj_t *parent = lv_obj_get_parent(btn);
        if (parent) {
            // 延迟删除，避免在事件处理中删除对象
            lv_obj_del_async(parent);
        }
    }
}

// 组件单击事件定时器回调
void component_timer_click_event(lv_timer_t * timer) {
    // 重置点击计数
    component_click_count = 0;
    // 清空定时器指针，避免野指针
    if (component_timer_click == timer) {
        component_timer_click = NULL;
    }
    lv_timer_del(timer); // 显式删除定时器
}

// 连线预览回调
void link_overview_cb(lv_event_t *e){
	  lv_obj_t *test_label = lv_label_create(structure_content);
		lv_label_set_text(test_label, "123");
	  if(start_component != NULL){
			  lv_point_t point;
        lv_indev_get_point(lv_indev_get_act(), &point);
			  draw_connection_line(start_component->x, start_component->y, point.x, point.y);
		}
}

// 连线按钮回调
void connect_btn_cb(lv_event_t *e) {
    link_state = !link_state;

    if (link_state) {
        // 开启连线功能
        lv_obj_set_style_bg_color(connect_btn, lv_color_hex(0x00FF00), 0);
        // 固化界面：禁用 structure_screen 和 structure_content 的滚动，防止连线时误滑动
        lv_obj_clear_flag(structure_screen, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(structure_content, LV_OBJ_FLAG_SCROLLABLE);
    } else {
        // 退出连线功能
        lv_obj_set_style_bg_color(connect_btn, lv_palette_main(LV_PALETTE_BLUE), 0);
        // 恢复滚动
        lv_obj_add_flag(structure_screen, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(structure_content, LV_OBJ_FLAG_SCROLLABLE);
    }
}

// 组件栏按钮事件回调
void component_bar_btn_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = lv_event_get_target(e);
    ComponentType type = (ComponentType)(intptr_t)lv_obj_get_user_data(btn);

    if (code == LV_EVENT_PRESSED) {
        // 开始拖拽
        drag_component_type = type;
        is_dragging_component = 1;
        
        // 创建拖拽预览
        drag_preview = lv_obj_create(structure_content);
        lv_obj_set_size(drag_preview, 120, 70);
        lv_obj_set_style_bg_color(drag_preview, lv_color_hex(0xE0E0E0), 0);
        lv_obj_set_style_border_width(drag_preview, 2, 0);
        lv_obj_set_style_border_color(drag_preview, lv_color_hex(0x0000FF), 0);
        lv_obj_set_style_opa(drag_preview, LV_OPA_COVER * 0.7f, 0);
        
        lv_point_t point;
        lv_indev_get_point(lv_indev_get_act(), &point);
        lv_obj_set_pos(drag_preview, point.x - 60, point.y - 35);
    } else if (code == LV_EVENT_PRESSING) {
        if (is_dragging_component && drag_preview) {
            // 更新拖拽预览位置
            lv_point_t point;
            lv_indev_get_point(lv_indev_get_act(), &point);
            lv_obj_set_pos(drag_preview, point.x - 60, point.y - 35);
        }
    } else if (code == LV_EVENT_RELEASED) {
        if (is_dragging_component) {
            // 结束拖拽
            if (drag_preview) {
                lv_point_t point;
                lv_indev_get_point(lv_indev_get_act(), &point);
                
                // 检查是否在画布区域内
                // 创建真实组件
                create_component(drag_component_type, point.x, point.y, "新组件");
                
                // 删除拖拽预览
                lv_obj_del_async(drag_preview);
                drag_preview = NULL;
            }
            
            is_dragging_component = 0;
            drag_component_type = -1;
        }
    }
}

// 画布点击回调（用于取消选中）

// ========== 结构框图图片管理 ==========

// 结构框图图片文件选择回调
static void struct_image_file_select_cb(lv_event_t *e) {
    if (struct_image_slot >= MAX_STRUCT_IMAGES) {
        // 查找空槽
        struct_image_slot = 0;
        while (struct_image_slot < MAX_STRUCT_IMAGES && struct_image_buffers[struct_image_slot] != NULL) struct_image_slot++;
        if (struct_image_slot >= MAX_STRUCT_IMAGES) {
            lv_obj_t *mb = lv_msgbox_create(lv_scr_act(), "提示", "图片数量已达上限(10张)", NULL, true);
            lv_obj_set_style_text_font(mb, &chinese_font_24, 0);
            lv_obj_center(mb);
            return;
        }
    }

    const char *filename = (const char *)lv_event_get_user_data(e);
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *file_dialog = btn ? lv_obj_get_parent(lv_obj_get_parent(btn)) : NULL;

    char filepath[256];
    snprintf(filepath, sizeof(filepath), "0:/%s", filename);

    FIL file;
    if (f_open(&file, filepath, FA_READ) != FR_OK) {
        lv_obj_t *mb = lv_msgbox_create(lv_scr_act(), "错误", "无法打开文件", NULL, true);
        lv_obj_set_style_text_font(mb, &chinese_font_24, 0);
        lv_obj_center(mb);
        if (filename) sdram_free((void *)filename);
        return;
    }

    FSIZE_t file_size = f_size(&file);
    if (file_size < 4) { f_close(&file); return; }

    UINT br;
    uint8_t hdr[4];
    f_read(&file, hdr, 4, &br);
    uint32_t hn = hdr[0] | (hdr[1] << 8) | (hdr[2] << 16) | (hdr[3] << 24);
    uint16_t w = (hn >> 10) & 0x7FF;
    uint16_t h = (hn >> 21) & 0x7FF;
    uint32_t data_size = (uint32_t)w * h * 3;
    uint32_t total_size = data_size + 4;

    if (file_size < total_size) { f_close(&file); return; }
    f_close(&file);

    // 分配内存
    struct_image_buffers[struct_image_slot] = (uint8_t *)sdram_malloc(total_size);
    if (!struct_image_buffers[struct_image_slot]) {
        lv_obj_t *mb = lv_msgbox_create(lv_scr_act(), "错误", "内存分配失败", NULL, true);
        lv_obj_set_style_text_font(mb, &chinese_font_24, 0);
        lv_obj_center(mb);
        if (filename) sdram_free((void *)filename);
        return;
    }

    if (f_open(&file, filepath, FA_READ) != FR_OK) {
        sdram_free(struct_image_buffers[struct_image_slot]);
        struct_image_buffers[struct_image_slot] = NULL;
        return;
    }
    f_read(&file, struct_image_buffers[struct_image_slot], total_size, &br);
    f_close(&file);

    // 保存文件名
    if (filename) {
        strncpy(struct_image_filenames[struct_image_slot], filename, 255);
        struct_image_filenames[struct_image_slot][255] = '\0';
        sdram_free((void *)filename);
    }

    // 创建图片描述符
    struct_image_structs[struct_image_slot] = (lv_img_dsc_t *)sdram_malloc(sizeof(lv_img_dsc_t));
    if (!struct_image_structs[struct_image_slot]) {
        sdram_free(struct_image_buffers[struct_image_slot]);
        struct_image_buffers[struct_image_slot] = NULL;
        return;
    }
    struct_image_structs[struct_image_slot]->header.always_zero = 0;
    struct_image_structs[struct_image_slot]->header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
    struct_image_structs[struct_image_slot]->header.w = w;
    struct_image_structs[struct_image_slot]->header.h = h;
    struct_image_structs[struct_image_slot]->header.reserved = 0;
    struct_image_structs[struct_image_slot]->data_size = data_size;
    struct_image_structs[struct_image_slot]->data = struct_image_buffers[struct_image_slot] + 4;

    struct_cur_img_buffer = struct_image_buffers[struct_image_slot];
    struct_cur_img_dsc = struct_image_structs[struct_image_slot];

    // 创建遮罩
    struct_img_overlay = lv_obj_create(structure_screen);
    lv_obj_set_size(struct_img_overlay, 1024, 600);
    lv_obj_set_pos(struct_img_overlay, 0, 0);
    lv_obj_set_style_bg_color(struct_img_overlay, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(struct_img_overlay, LV_OPA_50, 0);
    lv_obj_add_flag(struct_img_overlay, LV_OBJ_FLAG_CLICKABLE);

    struct_img_preview = lv_img_create(struct_img_overlay);
    lv_img_set_src(struct_img_preview, struct_image_structs[struct_image_slot]);
    lv_obj_set_size(struct_img_preview, w, h);
    lv_obj_set_style_transform_zoom(struct_img_preview, 256, 0);
    int cw = 1024, ch = 600;
    lv_obj_set_pos(struct_img_preview, (cw - w) / 2, (ch - h) / 2);
    lv_obj_add_event_cb(struct_img_preview, struct_image_drag_start_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(struct_img_preview, struct_image_drag_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(struct_img_preview, struct_image_drag_end_cb, LV_EVENT_RELEASED, NULL);

    struct_img_confirm_btn = lv_btn_create(struct_img_overlay);
    lv_obj_set_size(struct_img_confirm_btn, 120, 60);
    lv_obj_align(struct_img_confirm_btn, LV_ALIGN_BOTTOM_LEFT, 30, -30);
    lv_obj_t *cl = lv_label_create(struct_img_confirm_btn);
    lv_label_set_text(cl, "确定");
    lv_obj_set_style_text_font(cl, &chinese_font_24, 0);
    lv_obj_center(cl);
    lv_obj_add_event_cb(struct_img_confirm_btn, struct_image_confirm_cb, LV_EVENT_CLICKED, NULL);

    struct_img_cancel_btn = lv_btn_create(struct_img_overlay);
    lv_obj_set_size(struct_img_cancel_btn, 120, 60);
    lv_obj_align(struct_img_cancel_btn, LV_ALIGN_BOTTOM_LEFT, 170, -30);
    lv_obj_t *cl2 = lv_label_create(struct_img_cancel_btn);
    lv_label_set_text(cl2, "取消");
    lv_obj_set_style_text_font(cl2, &chinese_font_24, 0);
    lv_obj_center(cl2);
    lv_obj_add_event_cb(struct_img_cancel_btn, struct_image_cancel_edit_cb, LV_EVENT_CLICKED, NULL);

    if (file_dialog) lv_obj_del_async(file_dialog);
}

// 结构框图图片确认回调
static void struct_image_confirm_cb(lv_event_t *e) {
    if (!struct_img_preview || !struct_cur_img_dsc) return;

    int x = lv_obj_get_x(struct_img_preview);
    int y = lv_obj_get_y(struct_img_preview);

    lv_obj_t *final_img = lv_img_create(structure_content);
    lv_img_set_src(final_img, struct_cur_img_dsc);
    lv_obj_set_size(final_img, struct_cur_img_dsc->header.w, struct_cur_img_dsc->header.h);
    lv_obj_set_pos(final_img, x, y);
    lv_obj_set_style_opa(final_img, LV_OPA_COVER, 0);
    lv_obj_add_flag(final_img, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(final_img, LV_OBJ_FLAG_ADV_HITTEST);

    // 添加事件
    lv_obj_add_event_cb(final_img, struct_image_drag_start_cb, LV_EVENT_PRESSED, final_img);
    lv_obj_add_event_cb(final_img, struct_image_drag_cb, LV_EVENT_PRESSING, final_img);
    lv_obj_add_event_cb(final_img, struct_image_drag_end_cb, LV_EVENT_RELEASED, final_img);
    lv_obj_add_event_cb(final_img, struct_image_long_press_cb, LV_EVENT_LONG_PRESSED, final_img);
    lv_obj_set_user_data(final_img, struct_cur_img_dsc);
    lv_obj_move_to_index(final_img, 0);

    // 记录引用
    for (int i = 0; i < MAX_STRUCT_IMAGES; i++) {
        if (struct_image_buffers[i] == struct_cur_img_buffer) {
            struct_image_objects[i] = final_img;
            break;
        }
    }

    lv_obj_t *overlay = struct_img_overlay;
    struct_img_overlay = NULL;
    struct_img_preview = NULL;
    struct_img_confirm_btn = NULL;
    struct_img_cancel_btn = NULL;

    // 更新下次插入使用的槽位
    struct_image_slot = 0;
    while (struct_image_slot < MAX_STRUCT_IMAGES && struct_image_buffers[struct_image_slot] != NULL) struct_image_slot++;

    if (overlay) lv_obj_del_async(overlay);
}

// 结构框图图片取消编辑
static void struct_image_cancel_edit_cb(lv_event_t *e) {
    if (struct_cur_img_dsc) {
        if (struct_cur_img_buffer) sdram_free(struct_cur_img_buffer);
        sdram_free(struct_cur_img_dsc);
    }
    lv_obj_t *overlay = struct_img_overlay;
    struct_img_preview = NULL;
    struct_img_overlay = NULL;
    struct_img_confirm_btn = NULL;
    struct_img_cancel_btn = NULL;
    struct_cur_img_buffer = NULL;
    struct_cur_img_dsc = NULL;
    if (overlay) lv_obj_del_async(overlay);
}

// 结构框图图片拖动开始
static void struct_image_drag_start_cb(lv_event_t *e) {
    if (struct_img_menu_showing) return;
    lv_obj_t *target = lv_event_get_target(e);
    if (!target) return;
    struct_img_dragging = true;
    lv_indev_t *indev = lv_indev_get_act();
    if (indev) {
        lv_point_t pt;
        lv_indev_get_point(indev, &pt);
        struct_img_drag_sx = pt.x;
        struct_img_drag_sy = pt.y;
        // 记录初始触摸位置（长按检测用，不被拖动覆写）
        struct_img_touch_start_x = pt.x;
        struct_img_touch_start_y = pt.y;
    }
}

// 结构框图图片拖动过程
static void struct_image_drag_cb(lv_event_t *e) {
    if (!struct_img_dragging) return;
    lv_obj_t *target = lv_event_get_target(e);
    if (!target) return;
    lv_indev_t *indev = lv_indev_get_act();
    if (!indev) return;
    lv_point_t pt;
    lv_indev_get_point(indev, &pt);
    int dx = pt.x - struct_img_drag_sx;
    int dy = pt.y - struct_img_drag_sy;
    int cx = lv_obj_get_x(target);
    int cy = lv_obj_get_y(target);
    lv_obj_set_pos(target, cx + dx, cy + dy);
    struct_img_drag_sx = pt.x;
    struct_img_drag_sy = pt.y;
}

// 结构框图图片拖动结束
static void struct_image_drag_end_cb(lv_event_t *e) {
    struct_img_dragging = false;
}

// 结构框图图片长按删除菜单
static void struct_image_long_press_cb(lv_event_t *e) {
    if (struct_img_menu_showing) return;
    // 检查触摸是否移动过大（区分长按和拖动）
    lv_indev_t *indev = lv_event_get_indev(e);
    if (indev) {
        lv_point_t pt;
        lv_indev_get_point(indev, &pt);
        int move_x = abs(pt.x - struct_img_touch_start_x);
        int move_y = abs(pt.y - struct_img_touch_start_y);
        if (move_x > 10 || move_y > 10) return; // 移动超过10px，视为拖动而非长按
    }
    lv_obj_t *img = lv_event_get_target(e);
    if (!img) return;
    struct_img_menu_showing = true;

    lv_obj_t *container = lv_obj_create(structure_content);
    lv_obj_set_size(container, 390, 80);
    int ix = lv_obj_get_x(img), iy = lv_obj_get_y(img);
    lv_obj_set_x(container, ix + lv_obj_get_width(img)/2 - 195);
    lv_obj_set_y(container, iy - 110);
    lv_obj_set_style_bg_color(container, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(container, 2, 0);
    lv_obj_set_style_border_color(container, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(container, 10, 0);
    lv_obj_add_flag(container, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *del_btn = lv_btn_create(container);
    lv_obj_set_size(del_btn, 150, 60);
    lv_obj_align(del_btn, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_t *dl = lv_label_create(del_btn);
    lv_label_set_text(dl, "删除图片");
    lv_obj_set_style_text_font(dl, &chinese_font_24, 0);
    lv_obj_center(dl);
    lv_obj_add_event_cb(del_btn, struct_image_delete_cb, LV_EVENT_CLICKED, img);

    lv_obj_t *cancel_btn = lv_btn_create(container);
    lv_obj_set_size(cancel_btn, 150, 60);
    lv_obj_align(cancel_btn, LV_ALIGN_RIGHT_MID, -20, 0);
    lv_obj_t *cl = lv_label_create(cancel_btn);
    lv_label_set_text(cl, "取消");
    lv_obj_set_style_text_font(cl, &chinese_font_24, 0);
    lv_obj_center(cl);
    lv_obj_add_event_cb(cancel_btn, struct_img_cancel_btn_cb, LV_EVENT_CLICKED, NULL);
}

// 结构框图图片删除
static void struct_image_delete_cb(lv_event_t *e) {
    lv_obj_t *img = (lv_obj_t *)lv_event_get_user_data(e);
    if (!img) return;

    lv_img_dsc_t *dsc = (lv_img_dsc_t *)lv_obj_get_user_data(img);
    int slot = -1;
    for (int i = 0; i < MAX_STRUCT_IMAGES; i++) {
        if (struct_image_structs[i] == dsc) { slot = i; break; }
    }

    if (dsc) {
        if (dsc->data) {
            uint8_t *buf = (uint8_t *)dsc->data - 4;
            sdram_free(buf);
        }
        sdram_free(dsc);
        if (slot >= 0) {
            struct_image_buffers[slot] = NULL;
            struct_image_structs[slot] = NULL;
            struct_image_filenames[slot][0] = '\0';
            struct_image_objects[slot] = NULL;
            if (slot < struct_image_slot) struct_image_slot = slot;
        }
    }

    lv_obj_del_async(img);
    struct_img_menu_showing = false;
    lv_obj_t *btn = lv_event_get_target(e);
    if (btn) {
        lv_obj_t *p = lv_obj_get_parent(btn);
        if (p) lv_obj_del_async(p);
    }
}

// 结构框图图片取消按钮（长按菜单）
static void struct_img_cancel_btn_cb(lv_event_t *e) {
    struct_img_menu_showing = false;
    lv_obj_t *btn = lv_event_get_target(e);
    if (btn) {
        lv_obj_t *p = lv_obj_get_parent(btn);
        if (p) lv_obj_del_async(p);
    }
}

// 结构框图插入图片回调
void struct_insert_image_cb(lv_event_t *e) {
    lv_obj_t *file_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(file_dialog, 800, 600);
    lv_obj_center(file_dialog);
    lv_obj_set_style_bg_color(file_dialog, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(file_dialog, 2, 0);
    lv_obj_set_style_border_color(file_dialog, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(file_dialog, 10, 0);

    lv_obj_t *title = lv_label_create(file_dialog);
    lv_label_set_text(title, "选择图片文件");
    lv_obj_set_style_text_font(title, &chinese_font_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t *list = lv_list_create(file_dialog);
    lv_obj_set_size(list, 760, 400);
    lv_obj_align(list, LV_ALIGN_CENTER, 0, 0);

    DIR dir;
    FILINFO fno;
    if (f_opendir(&dir, "0:/") == FR_OK) {
        while (1) {
            if (f_readdir(&dir, &fno) != FR_OK || fno.fname[0] == 0) break;
            if (!(fno.fattrib & AM_DIR)) {
                int len = strlen(fno.fname);
                if (len > 4 && strcasecmp(&fno.fname[len - 4], ".bin") == 0) {
                    lv_obj_t *item = lv_list_add_btn(list, NULL, fno.fname);
                    char *fc = (char *)sdram_malloc(len + 1);
                    if (fc) {
                        strcpy(fc, fno.fname);
                        lv_obj_add_event_cb(item, struct_image_file_select_cb, LV_EVENT_CLICKED, fc);
                    }
                }
            }
        }
        f_closedir(&dir);
    }

    lv_obj_t *cancel_btn = lv_btn_create(file_dialog);
    lv_obj_set_size(cancel_btn, 150, 60);
    lv_obj_align(cancel_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_t *cl = lv_label_create(cancel_btn);
    lv_label_set_text(cl, "取消");
    lv_obj_set_style_text_font(cl, &chinese_font_24, 0);
    lv_obj_center(cl);
    lv_obj_add_event_cb(cancel_btn, cancel_button_cb, LV_EVENT_CLICKED, NULL);
}
void canvas_click_cb(lv_event_t *e) {
    // 检查事件目标是否有效
    lv_obj_t *target = lv_event_get_target(e);
    if (!target) return;
    
    // 只有点击的是 structure_content 本身时才取消选中
    if (target == structure_content) {
        deselect_component();
    }
}
// 初始化结构框图组件库
void init_structure_components(lv_obj_t *parent) {
    // 创建左侧组件栏（固定）
    lv_obj_t *sidebar = lv_obj_create(parent);
    lv_obj_set_size(sidebar, 120, 600);
    lv_obj_set_pos(sidebar, 0, 0);
    lv_obj_set_style_bg_color(sidebar, lv_color_hex(0xF0F0F0), 0);
    // 固定左侧工具栏，使其无法滑动
    lv_obj_set_scrollbar_mode(sidebar, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(sidebar, LV_DIR_NONE);
    
    // 创建组件按钮
    for (int i = 0; i < 8; i++) {
        lv_obj_t *btn = lv_btn_create(sidebar);
        lv_obj_set_size(btn, 100, 60);
        lv_obj_set_pos(btn, 10, 20 + i * 70);
        
        lv_obj_t *label = lv_label_create(btn);
        lv_label_set_text(label, component_btns[i].name);
        lv_obj_set_style_text_font(label, &chinese_font_24, 0);
        lv_obj_center(label);
        
        // 设置用户数据
        lv_obj_set_user_data(btn, (void *)(intptr_t)component_btns[i].type);
        
        // 添加事件回调
        lv_obj_add_event_cb(btn, component_bar_btn_cb, LV_EVENT_ALL, NULL);
    }
    
    // 创建顶部工具栏（固定）
    lv_obj_t *toolbar = lv_obj_create(parent);
    lv_obj_set_size(toolbar, 1024, 60);
    lv_obj_set_pos(toolbar, 0, 0);
    lv_obj_set_style_bg_color(toolbar, lv_color_hex(0xD0D0D0), 0);
    // 固定顶部工具栏，使其无法滑动
    lv_obj_set_scrollbar_mode(toolbar, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_dir(toolbar, LV_DIR_NONE);
    
    // 按钮配置：插入、导出、打开、保存、连线、清空、返回，共7个按钮
    int btn_count = 7;
    int btn_width = 95;
    int btn_height = 45;
    int start_x = 10;
    int spacing = (1024 - start_x * 2 - btn_width * btn_count) / (btn_count - 1);
    int y_pos = -15;
    int btn_index = 0;
    
    // 创建插入图片按钮
    lv_obj_t *insert_btn = lv_btn_create(toolbar);
    lv_obj_set_size(insert_btn, btn_width, btn_height);
    lv_obj_set_pos(insert_btn, start_x + (btn_width + spacing) * btn_index++, y_pos);
    lv_obj_add_event_cb(insert_btn, struct_insert_image_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *insert_label = lv_label_create(insert_btn);
    lv_label_set_text(insert_label, "插入");
    lv_obj_set_style_text_font(insert_label, &chinese_font_24, 0);
    lv_obj_center(insert_label);

    // 创建导出按钮
    lv_obj_t *export_btn = lv_btn_create(toolbar);
    lv_obj_set_size(export_btn, btn_width, btn_height);
    lv_obj_set_pos(export_btn, start_x + (btn_width + spacing) * btn_index++, y_pos);
    lv_obj_add_event_cb(export_btn, export_btn_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *export_label = lv_label_create(export_btn);
    lv_label_set_text(export_label, "导出");
    lv_obj_set_style_text_font(export_label, &chinese_font_24, 0);
    lv_obj_center(export_label);
    
    // 创建打开按钮
    lv_obj_t *open_btn = lv_btn_create(toolbar);
    lv_obj_set_size(open_btn, btn_width, btn_height);
    lv_obj_set_pos(open_btn, start_x + (btn_width + spacing) * btn_index++, y_pos);
    lv_obj_add_event_cb(open_btn, open_btn_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *open_label = lv_label_create(open_btn);
    lv_label_set_text(open_label, "打开");
    lv_obj_set_style_text_font(open_label, &chinese_font_24, 0);
    lv_obj_center(open_label);
    
    // 创建保存按钮
    lv_obj_t *save_btn = lv_btn_create(toolbar);
    lv_obj_set_size(save_btn, btn_width, btn_height);
    lv_obj_set_pos(save_btn, start_x + (btn_width + spacing) * btn_index++, y_pos);
    lv_obj_add_event_cb(save_btn, save_btn_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *save_label = lv_label_create(save_btn);
    lv_label_set_text(save_label, "保存");
    lv_obj_set_style_text_font(save_label, &chinese_font_24, 0);
    lv_obj_center(save_label);
    
    // 创建连线按钮
    connect_btn = lv_btn_create(toolbar);
    lv_obj_set_size(connect_btn, btn_width, btn_height);
    lv_obj_set_pos(connect_btn, start_x + (btn_width + spacing) * btn_index++, y_pos);
    lv_obj_add_event_cb(connect_btn, connect_btn_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *connect_label = lv_label_create(connect_btn);
    lv_label_set_text(connect_label, "连线");
    lv_obj_set_style_text_font(connect_label, &chinese_font_24, 0);
    lv_obj_center(connect_label);
    
    // 创建清空按钮
    lv_obj_t *clear_btn = lv_btn_create(toolbar);
    lv_obj_set_size(clear_btn, btn_width, btn_height);
    lv_obj_set_pos(clear_btn, start_x + (btn_width + spacing) * btn_index++, y_pos);
    lv_obj_add_event_cb(clear_btn, clear_canvas_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *clear_label = lv_label_create(clear_btn);
    lv_label_set_text(clear_label, "清空");
    lv_obj_set_style_text_font(clear_label, &chinese_font_24, 0);
    lv_obj_center(clear_label);
    
    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(toolbar);
    lv_obj_set_size(back_btn, btn_width, btn_height);
    lv_obj_set_pos(back_btn, start_x + (btn_width + spacing) * btn_index++, y_pos);
    lv_obj_add_event_cb(back_btn, back_to_main_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese_font_24, 0);
    lv_obj_center(back_label);
    
    // 创建内容容器（用于缩放）
    structure_content = lv_obj_create(parent);
		lv_obj_set_size(structure_content, 904, 540);
    lv_obj_set_pos(structure_content, 120, 60);
    lv_obj_set_style_bg_opa(structure_content, 0, 0);
    lv_obj_set_style_border_width(structure_content, 5, 0);
		lv_obj_add_event_cb(structure_content, container_scroll_cb, LV_EVENT_PRESSED, structure_content);
    
    // 添加画布点击事件（用于取消选中）
    //lv_obj_add_event_cb(structure_content, canvas_click_cb, LV_EVENT_CLICKED, NULL);
    
    // 移除容器拖动事件，只保留组件拖动功能
    // 已移除：容器拖动事件回调
}

// 创建结构框图（保留原有功能）
void create_structure_diagram(lv_obj_t *parent) {
    // 初始化组件库
    init_structure_components(parent);
    
    // 创建默认组件
    create_component(COMPONENT_RECTANGLE, 562, 150, "系统");
    create_component(COMPONENT_ROUNDED_RECT, 412, 300, "模块1");
    create_component(COMPONENT_ROUNDED_RECT, 712, 300, "模块2");
}
// 文本框值变化回调函数
static void textarea_value_changed_cb(lv_event_t *e) {
    if (!editing_component || !editing_textarea) return;
    
    // 获取当前文本
    const char *text = lv_textarea_get_text(editing_textarea);
    if (!text) return;
    
    // 获取屏幕尺寸
    lv_obj_t *current_screen = lv_scr_act();
    int screen_w = lv_obj_get_width(current_screen);
    int screen_h = lv_obj_get_height(current_screen);
    
    // 设置最大宽度（为屏幕宽度减去边距）
    int max_width = screen_w - 50;
    
    // 测量文本尺寸
    lv_point_t size;
    lv_txt_get_size(&size, text, &chinese_font_24, 0, 0, max_width, LV_TEXT_FLAG_NONE);
    int text_width = size.x;
    int text_height = size.y;
    
    // 计算组件新尺寸（加上边距）
    int new_width = text_width + 20; // 左右各留10px边距
    int new_height = text_height + 20; // 上下各留10px边距
    
    // 设置最小尺寸
    if (new_width < 120) new_width = 120;
    if (new_height < 70) new_height = 70;
    
    // 设置最大尺寸
    if (new_width > max_width) new_width = max_width;
    if (new_height > screen_h - 50) new_height = screen_h - 50;
    
    // 圆形组件保持宽高相等
    if (editing_component->type == COMPONENT_CIRCLE) {
        int max_dim = (new_width > new_height) ? new_width : new_height;
        new_width = max_dim;
        new_height = max_dim;
    }
    
    // 更新组件尺寸
    editing_component->width = new_width;
    editing_component->height = new_height;
    lv_obj_set_size(editing_component->obj, new_width, new_height);
    
    // 重新定位组件
    lv_obj_set_pos(editing_component->obj, editing_component->x - new_width/2, editing_component->y - new_height/2);
    
    // 重新居中标签
    if (editing_component->label) {
        lv_obj_center(editing_component->label);
    }
    
    // 同步调整文本框大小和位置（固定在屏幕上半部分中心）
    lv_obj_set_size(editing_textarea, 400, 60);
    int textarea_x = (screen_w - 400) / 2;
    int textarea_y = 30;
    lv_obj_set_pos(editing_textarea, textarea_x, textarea_y);
    
    // 更新连线
    update_connections(editing_component);
    
    // 强制刷新
    lv_obj_invalidate(editing_component->obj);
    lv_obj_invalidate(editing_textarea);
}
