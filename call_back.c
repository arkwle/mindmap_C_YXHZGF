#include "mindset.h"
#include "lvgl.h"
#include "safety_protection.h"

// 区域定义
#define ZONE_MAIN        1
#define ZONE_THINKING    2
#define ZONE_STRUCTURE   3

extern Node *root_node;
extern lv_obj_t *mindmap_container;
extern lv_obj_t *editing_textarea;
extern Node *editing_node;
extern Component *editing_component;
extern lv_obj_t *editing_line_label;
extern Node *editing_line_label_node;
extern Connection *editing_line_label_conn;

extern lv_obj_t *main_screen;
extern lv_obj_t *thinking_screen;
extern lv_obj_t *structure_screen;
extern lv_obj_t *logo;
extern uint8_t *logo_buffer;
extern lv_img_dsc_t logo_struct;

// 全局中文输入法
extern lv_obj_t *thinking_pinyin_ime;
extern lv_obj_t *structure_pinyin_ime;
extern lv_obj_t *thinking_keyboard;
extern lv_obj_t *structure_keyboard;

// 函数声明
extern void adjust_node_size(Node *node);
extern void canvas_zoom_in(void);
extern void canvas_zoom_out(void);

// 缩放相关变量
static int zoom_count = 0; // 缩放次数，正数表示放大，负数表示缩小
static const int MAX_ZOOM_DIFF = 5; // 最大缩放次数差
float current_scale = 1.0f; // 当前缩放比例
static const float SCALE_STEP = 1.2f; // 缩放步长
extern lv_obj_t *structure_screen;
extern lv_obj_t *thinking_screen;

// 函数声明
static void scale_nodes_and_connections(float scale_factor);
static void scale_node_recursive(Node *node, float scale_factor, int root_x, int root_y);
		
void back_to_main_cb(lv_event_t *e)
{
    // 防护检查
    if (!safety_check_operation(ZONE_MAIN)) return;
    safety_start_operation();
    
    lv_scr_load(main_screen);
    
    safety_end_operation();
}

void switch_to_thinking_cb(lv_event_t *e)
{
    // 防护检查
    if (!safety_check_operation(ZONE_THINKING)) return;
    safety_start_operation();
    
    if(thinking_screen == NULL)
    {
        thinking_screen_init();
        // 检查超时
        if (safety_check_timeout()) {
            safety_end_operation();
            return;
        }
    }
    lv_scr_load(thinking_screen);
    // 只在第一次创建思维导图输入法
    if(thinking_pinyin_ime == NULL) {
        thinking_pinyin_ime = lv_ime_pinyin_create(thinking_screen);
        lv_obj_set_style_text_font(thinking_pinyin_ime, &chinese_font_24, 0);
			  thinking_keyboard = lv_keyboard_create(thinking_screen);
        lv_obj_add_event_cb(thinking_keyboard, keyboard_ok_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_add_flag(thinking_keyboard, LV_OBJ_FLAG_HIDDEN);
			  lv_ime_pinyin_set_keyboard(thinking_pinyin_ime, thinking_keyboard);
    }
    
    safety_end_operation();
}

void switch_to_structure_cb(lv_event_t *e)
{
    // 防护检查
    if (!safety_check_operation(ZONE_STRUCTURE)) return;
    safety_start_operation();
    if(structure_screen == NULL)
    {
        structure_screen_init();
        // 检查超时
        if (safety_check_timeout()) {
            safety_end_operation();
            return;
        }
    }
    lv_scr_load(structure_screen);
		if(structure_pinyin_ime == NULL) {
        structure_pinyin_ime = lv_ime_pinyin_create(structure_screen);
        lv_obj_set_style_text_font(structure_pinyin_ime, &chinese_font_24, 0);
			  structure_keyboard = lv_keyboard_create(structure_screen);
        lv_obj_add_event_cb(structure_keyboard, keyboard_ok_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_add_flag(structure_keyboard, LV_OBJ_FLAG_HIDDEN);
			  lv_ime_pinyin_set_keyboard(structure_pinyin_ime, structure_keyboard);
    }
    
    safety_end_operation();
}

void keyboard_ok_cb(lv_event_t *e)
{
    lv_obj_t *kb = lv_event_get_target(e);
    uint16_t btn_id = lv_btnmatrix_get_selected_btn(kb);
    const char *btn_text = lv_keyboard_get_btn_text(kb, btn_id);

    if(strcmp(btn_text, LV_SYMBOL_OK) == 0)
    {
        lv_obj_t *ta = lv_keyboard_get_textarea(kb);
        if (!ta) return; // 安全保护：没有关联的文本框则不处理
        const char *input_text = lv_textarea_get_text(ta);
        
        // 如果有正在编辑的思维导图连线标签，更新其文本（优先处理，与节点编辑互斥）
        if (editing_line_label_node && editing_line_label) {
            lv_label_set_text(editing_line_label, input_text);
            lv_obj_set_style_text_font(editing_line_label, &chinese_font_24, 0);
            editing_line_label_node = NULL;
            editing_line_label = NULL;
            editing_node = NULL; // 清除节点编辑状态，防止误更新
        }
        // 如果有正在编辑的节点，更新其标签文本
        else if (editing_node) {
            lv_label_set_text(editing_node->label, input_text);
            lv_obj_set_style_text_font(editing_node->label, &chinese_font_24, 0);
            // 调整节点大小
            adjust_node_size(editing_node);
            editing_node = NULL;
        }
        
        // 如果有正在编辑的结构框图组件，更新其标签文本
        if (editing_component) {
            lv_label_set_text(editing_component->label, input_text);
            lv_obj_set_style_text_font(editing_component->label, &chinese_font_24, 0);
            // 调整组件大小
            adjust_component_size(editing_component);
            editing_component = NULL;
        }
        
        // 如果有正在编辑的结构框图连线标签，更新其文本
        if (editing_line_label_conn && editing_line_label_conn->label) {
            lv_label_set_text(editing_line_label_conn->label, input_text);
            lv_obj_set_style_text_font(editing_line_label_conn->label, &chinese_font_24, 0);
            editing_line_label_conn = NULL;
        }

        // 清空文本框
        lv_textarea_set_text(ta, "");

        // 隐藏输入框
        if (ta) {
            lv_obj_add_flag(ta, LV_OBJ_FLAG_HIDDEN);
        }
        // 隐藏键盘
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
        // 隐藏输入法
        if (thinking_pinyin_ime) {
            lv_obj_add_flag(thinking_pinyin_ime, LV_OBJ_FLAG_HIDDEN);
        }
        if (structure_pinyin_ime) {
            lv_obj_add_flag(structure_pinyin_ime, LV_OBJ_FLAG_HIDDEN);
        }
        // 清空键盘的文本框关联，防止问题
        lv_keyboard_set_textarea(kb, NULL);
        // 确保所有编辑状态被重置
        editing_node = NULL;
        editing_component = NULL;
        editing_line_label = NULL;
        editing_line_label_node = NULL;
        editing_line_label_conn = NULL;
    }
}

// 跳过动画回调
void skip_anim_cb(lv_event_t *e) {
	  static char only_once = 1;
	  if(only_once){
		  	lv_anim_timeline_t *timeline = (lv_anim_timeline_t *)lv_event_get_user_data(e);
		  lv_anim_timeline_set_progress(timeline, 32767);
		  lv_anim_timeline_del(timeline);
		  // 确保开发者说明按钮显示
		  if(developer_notes_btn) {
			  lv_obj_set_style_opa(developer_notes_btn, LV_OPA_COVER, 0);
		  }
		  only_once = 0;
	}
}

void fade_in_cb(void *anim, uint8_t opa) {
		lv_obj_set_style_opa(anim, opa, 0);
}

void rotate_cb(void *anim, uint16_t angle) {
		lv_img_set_angle(anim, angle);
}

void logo_zoom_in_cb(void *anim, uint16_t scale){
	  lv_img_set_zoom(anim, scale);
}

// 界面放大回调
void zoom_in_cb(lv_event_t *e) {
    lv_obj_t *target = (lv_obj_t *)lv_event_get_user_data(e);
    if (!target) return;
    
    // 防护检查 - 根据当前屏幕选择区域
    lv_obj_t *current_screen = lv_scr_act();
    uint8_t zone = (current_screen == structure_screen) ? ZONE_STRUCTURE : ZONE_THINKING;
    
    if (!safety_check_operation(zone)) return;
    safety_start_operation();
    
    if (current_screen == structure_screen) {
        // 结构框图界面使用专用的缩放函数
        canvas_zoom_in();
    } 
	else if (current_screen == thinking_screen) {
        // 思维导图界面使用节点和连线缩放
        // 检查缩放次数差
        if (zoom_count >= MAX_ZOOM_DIFF) {
            lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "提示", "已经达到极限了呢", NULL, true);
		        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
            lv_obj_center(msg_box);
            safety_end_operation();
            return;
        }
        
        zoom_count++;
        float scale_factor = SCALE_STEP;
        current_scale *= scale_factor;
        scale_nodes_and_connections(scale_factor);
    }
    
    safety_end_operation();
}

// 界面缩小回调
void zoom_out_cb(lv_event_t *e) {
    lv_obj_t *target = (lv_obj_t *)lv_event_get_user_data(e);
    if (!target) return;
    
    // 防护检查 - 根据当前屏幕选择区域
    lv_obj_t *current_screen = lv_scr_act();
    uint8_t zone = (current_screen == structure_screen) ? ZONE_STRUCTURE : ZONE_THINKING;
    
    if (!safety_check_operation(zone)) return;
    safety_start_operation();
    
    extern lv_obj_t *structure_screen;
    extern lv_obj_t *thinking_screen;
    
    if (current_screen == structure_screen) {
        // 结构框图界面使用专用的缩放函数
        canvas_zoom_out();
    } else if (current_screen == thinking_screen) {
        // 思维导图界面使用节点和连线缩放
        // 检查缩放次数差
        if (zoom_count <= -MAX_ZOOM_DIFF) {
            lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "提示", "已经达到极限了呢", NULL, true);
		  lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
            lv_obj_center(msg_box);
            safety_end_operation();
            return;
        }
        
        zoom_count--;
        float scale_factor = 1.0f / SCALE_STEP;
        current_scale *= scale_factor;
        scale_nodes_and_connections(scale_factor);
    }
    
    safety_end_operation();
}

// 缩放所有节点和连线
static void scale_nodes_and_connections(float scale_factor) {
    extern Node *root_node;
    if (root_node) {
        // 保存根节点位置作为中心点
        int root_x = root_node->x;
        int root_y = root_node->y;

        // 递归缩放所有节点和连线，以根节点为中心
        scale_node_recursive(root_node, scale_factor, root_x, root_y);

        // 刷新所有连线端点和标签位置，确保标签随缩放移动
        refresh_all_connection_positions(root_node);
    }
}

// 递归缩放节点和连线
static void scale_node_recursive(Node *node, float scale_factor, int root_x, int root_y) {
    if (!node) return;
    
    // 计算节点相对于根节点的偏移
    int delta_x = node->x - root_x;
    int delta_y = node->y - root_y;
    
    // 缩放偏移量，实现以根节点为中心的缩放
    int new_delta_x = (int)(delta_x * scale_factor);
    int new_delta_y = (int)(delta_y * scale_factor);
    
    // 更新节点位置
    node->x = root_x + new_delta_x;
    node->y = root_y + new_delta_y;
    
    // 缩放节点大小
    int current_width = lv_obj_get_width(node->node);
    int current_height = lv_obj_get_height(node->node);
    int new_width = (int)(current_width * scale_factor);
    int new_height = (int)(current_height * scale_factor);
    lv_obj_set_size(node->node, new_width, new_height);
    
    // 重新定位节点
    lv_obj_set_pos(node->node, node->x - new_width/2, node->y - new_height/2);
    
    // 缩放标签字体大小
    // 由于LVGL的字体是固定大小的，这里我们保持字体大小不变
    // 在实际应用中，应该根据缩放比例选择合适的字体
    // 例如：if (current_scale > 1.5) 使用更大的字体，if (current_scale < 0.8) 使用更小的字体
    
    // 缩放连线宽度
    if (node->parent_line) {
        int line_width = lv_obj_get_style_line_width(node->parent_line, 0);
        int new_line_width = (int)(line_width * scale_factor);
        if (new_line_width < 1) new_line_width = 1;
        lv_obj_set_style_line_width(node->parent_line, new_line_width, 0);
    }
    
    // 缩放与子节点的连线
    for (int i = 0; i < node->child_count; i++) {
        if (node->child_lines[i]) {
            int line_width = lv_obj_get_style_line_width(node->child_lines[i], 0);
            int new_line_width = (int)(line_width * scale_factor);
            if (new_line_width < 1) new_line_width = 1;
            lv_obj_set_style_line_width(node->child_lines[i], new_line_width, 0);
        }
        
        // 递归缩放子节点
        if (node->children[i]) {
            scale_node_recursive(node->children[i], scale_factor, root_x, root_y);
        }
    }
}

// 在结构框图中绘制节点形状
void draw_shape_cb(lv_event_t *e){
	  // 检查事件和参数是否有效
	  if (!e) return;
	  
	  lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
	  if (!ctx) return;
	  
	  lv_obj_t *btn = lv_event_get_target(e);
	  if (!btn) return;
	  
	  Component *target = (Component *)(e->user_data);
	  if (!target) return;

	  // 绘制开始
	  if(target->type == COMPONENT_RECTANGLE){
		  target->width = 120;
		  target->height = 70;
		  lv_obj_set_size(btn, 120, 70);
		  lv_obj_set_style_border_width(btn, 2, 0);
	}
	else if(target->type == COMPONENT_ROUNDED_RECT){
		  target->width = 120;
		  target->height = 70;
		  lv_obj_set_size(btn, 120, 70);
		  lv_obj_set_style_radius(btn, 15, 0);
		  lv_obj_set_style_border_width(btn, 2, 0);
	}
	else if(target->type == COMPONENT_DIAMOND){
		  target->width = 120;
		  target->height = 70;
		  lv_obj_set_size(btn, 120, 70);
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_line_dsc_t line_dsc;
		  lv_draw_line_dsc_init(&line_dsc);
		  line_dsc.color = lv_color_hex(0x000000);
		  line_dsc.width = 2;
		  lv_point_t p[4] = {{60, 0}, {120, 35}, {60, 70}, {0, 35}};
		  for(int i = 0; i < 4; ++i){
			  p[i].x += area.x1;
			  p[i].y += area.y1;
		  }
		  for(int i = 0; i < 4; ++i){
			  lv_draw_line(ctx, &line_dsc, &p[i], &p[(i + 1) % 4]);
		  }
	}
	else if(target->type == COMPONENT_PARALLELOGRAM){
		  target->width = 120;
		  target->height = 70;
		  lv_obj_set_size(btn, 120, 70);
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_line_dsc_t line_dsc;
		  lv_draw_line_dsc_init(&line_dsc);
		  line_dsc.color = lv_color_hex(0x000000);
		  line_dsc.width = 2;
		  lv_point_t p[4] = {{30, 0}, {120, 0}, {90, 70}, {0, 70}};
		  for(int i = 0; i < 4; ++i){
			  p[i].x += area.x1;
			  p[i].y += area.y1;
		  }
		  for(int i = 0; i < 4; ++i){
			  lv_draw_line(ctx, &line_dsc, &p[i], &p[(i + 1) % 4]);
		  }
	}
	else if(target->type == COMPONENT_TRAPEZOID){
		  target->width = 120;
		  target->height = 70;
		  lv_obj_set_size(btn, 120, 70);
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_line_dsc_t line_dsc;
		  lv_draw_line_dsc_init(&line_dsc);
		  line_dsc.color = lv_color_hex(0x000000);
		  line_dsc.width = 2;
		  lv_point_t p[4] = {{30, 0}, {90, 0}, {120, 70}, {0, 70}};
		  for(int i = 0; i < 4; ++i){
			  p[i].x += area.x1;
			  p[i].y += area.y1;
		  }
		  for(int i = 0; i < 4; ++i){
			  lv_draw_line(ctx, &line_dsc, &p[i], &p[(i + 1) % 4]);
		  }
	}
	else if(target->type == COMPONENT_CIRCLE){
		  lv_obj_set_size(btn, 120, 120);
		  target->width = target->height = 120;
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_rect_dsc_t dsc;
		  lv_draw_rect_dsc_init(&dsc);
		  dsc.bg_opa = LV_OPA_TRANSP;
		  dsc.border_width = 2;
		  dsc.border_color = lv_color_hex(0x000000);
		  dsc.radius = LV_RADIUS_CIRCLE;
		  lv_draw_rect(ctx, &dsc, &area);
	}
	else if(target->type == COMPONENT_ARROW){
		  target->width = 120;
		  target->height = 70;
		  lv_obj_set_size(btn, 120, 70);
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_line_dsc_t line_dsc;
		  lv_draw_line_dsc_init(&line_dsc);
		  line_dsc.color = lv_color_hex(0x000000);
		  line_dsc.width = 2;
		  lv_point_t p[7] = {{0, 15}, {80, 15}, {80, 0}, {120, 35}, {80, 70}, {80, 55}, {0, 55}};
		  for(int i = 0; i < 7; ++i){
			  p[i].x += area.x1;
			  p[i].y += area.y1;
		  }
		  for(int i = 0; i < 7; ++i){
			  lv_draw_line(ctx, &line_dsc, &p[i], &p[(i + 1) % 7]);
		  }
	}
}

// 开发者说明按钮回调
void developer_notes_cb(lv_event_t *e) {
    // 创建开发者说明对话框
    lv_obj_t *dialog = lv_msgbox_create(lv_scr_act(), " ", 
        "本软件是基于 LVGL 嵌入式图形库开发的触摸屏离线绘图工具  适配 1024*600 分辨率触控屏 由华中科技大学人工智能启明实验班杨旭昊与查贵凡开发 软件核心搭载思维导图 结构框图双绘图模式 内置 8 种国标规范框图组件 集成 LVGL 中文拼音输入法 支持画布平移缩放 组件拖拽编辑 自动关联连线 SD 卡图片插入编辑等核心能力 同时提供自定义工程文件保存 / 打开 画布 BMP 一键导出功能 操作贴合触控交互习惯 全程响应流畅无卡顿 ", 
        NULL, true);
    
    // 设置对话框大小
    lv_obj_set_size(dialog, 800, 400);
    
    // 居中显示
    lv_obj_center(dialog);
    
    // 设置文本字体
    lv_obj_t *content = lv_msgbox_get_content(dialog);
    if (content) {
        lv_obj_set_style_text_font(content, &chinese_font_24, 0);
        lv_obj_set_style_text_align(content, LV_TEXT_ALIGN_LEFT, 0);
    }
}
