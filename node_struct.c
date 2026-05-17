#include "mindset.h"
#include "lvgl.h"
#include "safety_protection.h"
#include <string.h>
#include <math.h>

#define ZONE_THINKING    2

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

Node *root_node = NULL;
lv_obj_t *mindmap_container = NULL;
lv_obj_t *editing_textarea = NULL;
Node *editing_node = NULL;

// 拖动相关变量
bool node_dragging = false;
int drag_start_x = 0;
int drag_start_y = 0;

// 图片相关数组
uint8_t image_id;
uint8_t *image_buffers[5];
lv_img_dsc_t *image_structs[5];
char image_filenames[5][256];      // 每个图片对应的文件名
lv_obj_t *image_objects[5];        // 确认放置后的图片对象

// 连线标签编辑相关
lv_obj_t *editing_line_label = NULL;
Node *editing_line_label_node = NULL;

// 长按时间
#define LONG_PRESS_TIME 500

// 函数声明
void update_node_connections(Node *node);
void adjust_node_size(Node *node);
void adjust_child_positions(Node *node);
void image_file_select_cb(lv_event_t *e);
void cancel_button_cb(lv_event_t *e);
void image_drag_start_cb(lv_event_t *e);
void image_drag_cb(lv_event_t *e);
void image_drag_end_cb(lv_event_t *e);
void image_long_press_cb(lv_event_t *e);
void image_delete_cb(lv_event_t *e);
void image_confirm_cb(lv_event_t *e);
void image_cancel_edit_cb(lv_event_t *e);
void image_zoom_in_btn_cb(lv_event_t *e);
void image_zoom_out_btn_cb(lv_event_t *e);
void cleanup_image_edit(void);
void export_canvas_cb(lv_event_t *e);
static void mindmap_line_label_click_cb(lv_event_t *e);
static void mindmap_label_timer_cb(lv_timer_t *t);
void save_project_cb(lv_event_t *e);

// 连线标签双击检测状态（文件级静态变量，供定时器回调重置）
static int line_label_click_count = 0;
static lv_timer_t *line_label_click_timer = NULL;
void open_project_cb(lv_event_t *e);

// 判断单机还是双击（延时250ms）
lv_timer_t *timer_click = NULL;
int click_count = 0;
Node *last_clicked_node = NULL;

uint16_t delta(uint16_t x, uint16_t y){
	  if(x > y){
			  return x - y;
		}
		return y - x;
}

// 节点点击回调
void node_click_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;
    
    // 检查是否是长按事件（如果是长按事件，不处理点击）
    static uint32_t press_start_time = 0;
	  static uint16_t start_x, start_y;
    
    // 获取事件类型
    lv_event_code_t code = lv_event_get_code(e);
    
	  if(code == LV_EVENT_PRESSED){
		    press_start_time = lv_tick_get();
			  start_x = node->x;
			  start_y = node->y;
		}
	  if(code == LV_EVENT_LONG_PRESSED){
			  if(delta(node->x, start_x) <= 10 && delta(node->y, start_y) <= 10){
					  node_long_press_cb(e);
				}
		}
		if(code == LV_EVENT_CLICKED){
			  // 检查是否是双击事件
        uint32_t current_time = lv_tick_get();
			
			  if(current_time - press_start_time > 400){
					  return;
				}
				if(delta(node->x, start_x) > 10 || delta(node->y, start_y) > 10){
					  return;
				}
        editing_node = node;
				// Reset double-click count when clicking different node
				if (node != last_clicked_node) {
				    click_count = 0;
				    if (timer_click) {
				        lv_timer_del(timer_click);
				        timer_click = NULL;
				    }
				}
				last_clicked_node = node;
				
				++click_count;
				
        if (click_count >= 2) {
            // 保存当前编辑节点
            
            // 获取当前活动屏幕
					  //structure_screen 待修改
            
					
					
            // 创建文本框
            if (!editing_textarea) {
                editing_textarea = lv_textarea_create(thinking_screen);
            }
						lv_obj_clear_flag(editing_textarea, LV_OBJ_FLAG_HIDDEN);
						lv_obj_set_pos(editing_textarea, node->x - lv_obj_get_width(node->node) / 2, node->y - lv_obj_get_height(node->node) / 2 * 3);
					  lv_obj_set_size(editing_textarea, lv_obj_get_width(node->node), lv_obj_get_height(node->node));
            // 设置文本框位置和内容
            lv_textarea_set_text(editing_textarea, lv_label_get_text(node->label));
						lv_obj_set_style_text_font(editing_textarea, &chinese_font_24, 0);
						
            						lv_keyboard_set_textarea(thinking_keyboard, editing_textarea);
						lv_obj_clear_flag(thinking_keyboard, LV_OBJ_FLAG_HIDDEN);
						lv_obj_clear_flag(thinking_pinyin_ime, LV_OBJ_FLAG_HIDDEN);

            // 聚焦文本框
            lv_obj_add_state(editing_textarea, LV_STATE_FOCUSED);
						
						click_count = 0;
						lv_timer_del(timer_click);
						timer_click = NULL;
            
            // 文本框的输入法关联已经在初始化时完成
            // 不需要单独设置
        } else if(click_count == 1){
					  if(timer_click != NULL){
							  lv_timer_del(timer_click);
							  timer_click = NULL;
						}
					  timer_click = lv_timer_create(timer_click_event, 250, node);
        }
		}
}

void timer_click_event(lv_timer_t * timer){
    // 先清理定时器引用和点击计数（无论后续操作是否成功）
    timer_click = NULL;
    click_count = 0;
    
    Node *node = timer->user_data;
    if (!node) {
        lv_timer_del(timer);
        return;
    }
    
    // 防护检查（不阻止状态清理）
    if (!safety_check_operation(ZONE_THINKING)) {
        lv_timer_del(timer);
        return;
    }
    safety_start_operation();
    
	  // 单击事件：创建子节点
    // 计算子节点位置，考虑当前缩放比例
    int child_x = node->x + (int)(HORIZONTAL_SPACING * current_scale);
    int child_y = node->y - (int)((node->child_count * VERTICAL_SPACING / 2) * current_scale) + (int)((node->child_count * VERTICAL_SPACING) * current_scale);
            
    // 创建子节点
    char text[20];
    sprintf(text, "子节点%d", node->child_count + 1);
    Node *child = create_node(mindmap_container, child_x, child_y, text, node->level + 1, node);
            
    if (child) {
        // 检查是否需要扩展子节点数组
        if (node->child_count >= node->children_capacity) {
            // 扩展容量为原来的2倍
            int new_capacity = node->children_capacity * 2;
            Node **new_children = (Node **)sdram_malloc(new_capacity * sizeof(Node *));
            lv_obj_t **new_child_lines = (lv_obj_t **)sdram_malloc(new_capacity * sizeof(lv_obj_t *));
            lv_obj_t **new_child_line_labels = (lv_obj_t **)sdram_malloc(new_capacity * sizeof(lv_obj_t *));

            // 复制现有数据
            for (int i = 0; i < node->child_count; i++) {
                new_children[i] = node->children[i];
                new_child_lines[i] = node->child_lines[i];
                new_child_line_labels[i] = node->child_line_labels[i];
            }

            // 初始化新分配的空间
            for (int i = node->child_count; i < new_capacity; i++) {
                new_children[i] = NULL;
                new_child_lines[i] = NULL;
                new_child_line_labels[i] = NULL;
            }

            // 释放旧数组并更新指针
            sdram_free(node->children);
            sdram_free(node->child_lines);
            sdram_free(node->child_line_labels);
            node->children = new_children;
            node->child_lines = new_child_lines;
            node->child_line_labels = new_child_line_labels;
            node->children_capacity = new_capacity;
        }

        int index = node->child_count;
        node->children[index] = child;
        node->child_count++;

        // 绘制连线并保存（含中点标签）
        node->child_lines[index] = draw_connection(mindmap_container, node->x, node->y, child->x, child->y, &node->child_line_labels[index], NULL);
        child->parent_line = node->child_lines[index];
        // 设置子节点的父连线标签
        child->parent_line_label = node->child_line_labels[index];
        // 为子节点的父连线标签添加双击事件
        if (node->child_line_labels[index]) {
            lv_obj_add_event_cb(node->child_line_labels[index], mindmap_line_label_click_cb, LV_EVENT_CLICKED, child);
        }
    }
    
    lv_timer_del(timer);
    safety_end_operation();
}

// 拖动开始回调
void node_drag_start_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;
    
    node_dragging = true;
    
    // 获取触摸位置
    lv_indev_t *indev = lv_event_get_indev(e);
    if (indev) {
        lv_point_t point;
        lv_indev_get_point(indev, &point);
        drag_start_x = point.x;
        drag_start_y = point.y;
    }
}

// 长按事件回调
void node_long_press_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;
    
    // 获取当前活动屏幕
    lv_obj_t *current_screen = lv_scr_act();
    
    // 创建一个容器来容纳按钮
    lv_obj_t *btn_container = lv_obj_create(mindmap_container);
    lv_obj_set_size(btn_container, 350, 80);
    lv_obj_set_x(btn_container, node->x - 175);
	  lv_obj_set_y(btn_container, node->y - 110);
    lv_obj_set_style_bg_color(btn_container, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(btn_container, 2, 0);
    lv_obj_set_style_border_color(btn_container, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(btn_container, 10, 0);
    
    // 创建删除按钮
    lv_obj_t *delete_btn = lv_btn_create(btn_container);
    lv_obj_set_size(delete_btn, 150, 60);
    lv_obj_align(delete_btn, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_t *delete_label = lv_label_create(delete_btn);
    lv_label_set_text(delete_label, "删除节点");
    lv_obj_set_style_text_font(delete_label, &chinese_font_24, 0);
    lv_obj_center(delete_label);
    
    // 创建取消按钮
    lv_obj_t *cancel_btn = lv_btn_create(btn_container);
    lv_obj_set_size(cancel_btn, 150, 60);
    lv_obj_align(cancel_btn, LV_ALIGN_RIGHT_MID, -20, 0);
    lv_obj_t *cancel_label = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_label, "取消");
    lv_obj_set_style_text_font(cancel_label, &chinese_font_24, 0);
    lv_obj_center(cancel_label);
    
    // 添加回调
    lv_obj_add_event_cb(delete_btn, delete_button_cb, LV_EVENT_CLICKED, node);
    lv_obj_add_event_cb(cancel_btn, cancel_button_cb, LV_EVENT_CLICKED, NULL);
}

// 拖动结束回调
void node_drag_end_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;
    
    node_dragging = false;
}

// 拖动过程回调
void node_drag_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node || !node_dragging) return;
    
    // 获取触摸位置
    lv_indev_t *indev = lv_event_get_indev(e);
    if (indev) {
        lv_point_t point;
        lv_indev_get_point(indev, &point);
        
        // 计算新位置
        int new_x = node->x + (point.x - drag_start_x);
        int new_y = node->y + (point.y - drag_start_y);
        
        // 更新节点位置
        node->x = new_x;
        node->y = new_y;
        lv_obj_set_pos(node->node, new_x - lv_obj_get_width(node->node)/2, new_y - lv_obj_get_height(node->node)/2);
        
        // 更新拖动起点
        drag_start_x = point.x;
        drag_start_y = point.y;
        
        // 更新节点连接，实现连线时刻更新
        update_node_connections(node);
    }
}

// 删除节点回调函数，用于LV_EVENT_DELETE事件
void node_delete_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;
    
    // 释放内存
    sdram_free(node);
}

// 删除节点函数
void delete_node(Node *node) {
    if (!node) return;
    
    // 后序递归删除所有子节点 - 使用临时变量保存child_count
    int temp_child_count = node->child_count;
    for (int i = temp_child_count - 1; i >= 0; i--) {
    if (node->children[i]) {
        delete_node(node->children[i]);
        node->children[i] = NULL;
    }
}
    
    // 从父节点中移除
    if (node->parent) {
        for (int i = 0; i < node->parent->child_count; i++) {
            if (node->parent->children[i] == node) {
                // 移动后面的子节点向前
                for (int j = i; j < node->parent->child_count - 1; j++) {
                    node->parent->children[j] = node->parent->children[j + 1];
                    node->parent->child_lines[j] = node->parent->child_lines[j + 1];
                    node->parent->child_line_labels[j] = node->parent->child_line_labels[j + 1];
                }
                // 清空最后一个位置的指针，避免残留无效指针
                node->parent->children[node->parent->child_count - 1] = NULL;
                node->parent->child_lines[node->parent->child_count - 1] = NULL;
                node->parent->child_line_labels[node->parent->child_count - 1] = NULL;
                node->parent->child_count--;
                break;
            }
        }
    }

    // 删除连线和标签
    if (node->parent_line) {
        lv_obj_del_async(node->parent_line);
        node->parent_line = NULL;
    }
    if (node->parent_line_label) {
        lv_obj_del_async(node->parent_line_label);
        node->parent_line_label = NULL;
    }

    for (int i = 0; i < temp_child_count; i++) {
        if (node->child_lines[i]) {
            lv_obj_del_async(node->child_lines[i]);
            node->child_lines[i] = NULL;
        }
        if (node->child_line_labels[i]) {
            lv_obj_del_async(node->child_line_labels[i]);
            node->child_line_labels[i] = NULL;
        }
    }

    // 释放动态分配的数组内存
    if (node->children) {
        sdram_free(node->children);
        node->children = NULL;
    }
    if (node->child_lines) {
        sdram_free(node->child_lines);
        node->child_lines = NULL;
    }
    if (node->child_line_labels) {
        sdram_free(node->child_line_labels);
        node->child_line_labels = NULL;
    }
    
    // 删除节点对象，并设置删除回调
    if (node->node) {
        // 添加删除回调，在LVGL对象销毁后释放节点内存
        lv_obj_add_event_cb(node->node, node_delete_cb, LV_EVENT_DELETE, node);
        lv_obj_del_async(node->node);
        node->node = NULL;
    } else {
        // 如果节点对象已不存在，直接释放内存
        sdram_free(node);
    }
}

// 清空思维导图
void clear_mindmap(void) {
    extern Node *root_node;
    if (root_node) {
        delete_node(root_node);
        root_node = NULL;
    }
}

// 清空思维导图回调
void clear_mindmap_cb(lv_event_t *e) {
    extern lv_obj_t *mindmap_container;
    clear_mindmap();
    if (mindmap_container) {
        int center_x = lv_obj_get_width(mindmap_container) / 2;
        int center_y = lv_obj_get_height(mindmap_container) / 2;
        extern Node *root_node;
        root_node = create_node(mindmap_container, center_x, center_y, "根节点", 0, NULL);
    }
}

// 图片相关变量
static lv_obj_t *image_preview = NULL;
static lv_obj_t *image_overlay = NULL;
static lv_obj_t *image_confirm_btn = NULL;
static lv_obj_t *image_cancel_btn = NULL;
static float image_scale = 1.0f;

static uint8_t *current_image_buffer = NULL;
static lv_img_dsc_t *current_img_dsc = NULL;

// 插入图片回调
void insert_image_cb(lv_event_t *e) {
    // 显示文件选择对话框
    lv_obj_t *file_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(file_dialog, 800, 600);
    lv_obj_center(file_dialog);
    lv_obj_set_style_bg_color(file_dialog, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(file_dialog, 2, 0);
    lv_obj_set_style_border_color(file_dialog, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(file_dialog, 10, 0);
    
    // 添加标题
    lv_obj_t *title = lv_label_create(file_dialog);
    lv_label_set_text(title, "选择图片文件");
    lv_obj_set_style_text_font(title, &chinese_font_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    // 创建文件列表
    lv_obj_t *list = lv_list_create(file_dialog);
    lv_obj_set_size(list, 760, 400);
    lv_obj_align(list, LV_ALIGN_CENTER, 0, 0);
    
    // 使用 FatFs 扫描 SD 卡获取 .bin 文件
    DIR dir;
    FILINFO fno;
    FRESULT res;
    
    // 打开目录
    res = f_opendir(&dir, "0:/");
    if (res == FR_OK) {
        while (1) {
            res = f_readdir(&dir, &fno);
					  
					
            if (res != FR_OK || fno.fname[0] == 0) break;
            
            // 跳过目录，只处理文件
            if (!(fno.fattrib & AM_DIR)) {
                // 检查是否是 .bin 后缀
                int len = strlen(fno.fname);
                if (len > 4 && strcasecmp(&fno.fname[len - 4], ".bin") == 0) {
                    // 添加到列表
                    lv_obj_t *item = lv_list_add_btn(list, NULL, fno.fname);
                    // 为每个文件名分配内存并添加回调
                    char *fname_copy = (char *)sdram_malloc(strlen(fno.fname) + 1);
                    if (fname_copy) {
                        strcpy(fname_copy, fno.fname);
                        lv_obj_add_event_cb(item, image_file_select_cb, LV_EVENT_CLICKED, fname_copy);
                    }
                }
            }
        }
        f_closedir(&dir);
    }
		

// ===================== 强制修复尺寸错误 =====================
// 把你代码里 所有 判断宽高的代码 直接注释掉！！！
// 例如：if(w == 120 || h == 70) 这种全部删掉
    
    // 添加取消按钮
    lv_obj_t *cancel_btn = lv_btn_create(file_dialog);
    lv_obj_set_size(cancel_btn, 150, 60);
    lv_obj_align(cancel_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_t *cancel_label = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_label, "取消");
    lv_obj_set_style_text_font(cancel_label, &chinese_font_24, 0);
    lv_obj_center(cancel_label);
    lv_obj_add_event_cb(cancel_btn, cancel_button_cb, LV_EVENT_CLICKED, NULL);
		
}

// 图片文件选择回调
void image_file_select_cb(lv_event_t *e) {
	  if(image_id >= 5){
			lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "提示", "已经达到图片数量上限", NULL, true);
		    lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
			  return;
		}
		//lv_obj_t *test_label = lv_label_create(thinking_screen);
	  //lv_label_set_text_fmt(test_label, "%d", image_id);
    const char *filename = (const char *)lv_event_get_user_data(e);

    // 获取按钮和父容器
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *file_dialog = NULL;
    if (btn) {
        file_dialog = lv_obj_get_parent(btn);
        if (file_dialog) {
            file_dialog = lv_obj_get_parent(file_dialog);
        }
    }

    // 清理之前未完成的图片数据（如果存在）
   /* if (current_img_dsc && current_image_buffer) {
        sdram_free(current_image_buffer);
        sdram_free(current_img_dsc);
        current_image_buffer = NULL;
        current_img_dsc = NULL;
    }*/

    // 构建完整路径
    char filepath[256];
    snprintf(filepath, sizeof(filepath), "0:/%s", filename);

    // 打开文件获取大小
    FIL file;
    FRESULT res;
    res = f_open(&file, filepath, FA_READ);
    if (res != FR_OK) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "无法打开文件", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        if (filename) sdram_free((void *)filename);
        return;
    }

    // 获取文件大小
    FSIZE_t file_size = f_size(&file);
    if (file_size < 4) {
        f_close(&file);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "文件格式错误", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        if (filename) sdram_free((void *)filename);
        return;
    }

    // 读取文件头 (项目自定义格式：前4字节 - 小端序：宽度2字节 + 高度2字节)
    UINT bytes_read;
    uint8_t header[4];
    res = f_read(&file, header, 4, &bytes_read);
    if (res != FR_OK || bytes_read != 4) {
        f_close(&file);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "读取文件头失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        if (filename) sdram_free((void *)filename);
        return;
    }

    // 解析文件头 - 小端序格式
		uint32_t header_n = header[0] | (header[1] << 8) | (header[2] << 16) | (header[3] << 24);
    uint16_t width = (header_n >> 10) & 0x7FF;
    uint16_t height = (header_n >> 21) & 0x7FF;

    // 根据检测到的格式计算内存大小
    uint32_t data_size, total_size;
    data_size = (uint32_t)width * (uint32_t)height * 3;
    total_size = data_size + 4;

    // 验证文件大小是否足够
    if (file_size < total_size) {
        f_close(&file);
        char err_msg[150];
        snprintf(err_msg, sizeof(err_msg), "文件大小不匹配\n格式: %s\n实际: %u",
                 "RGB565+Alpha", (unsigned int)file_size);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", err_msg, NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        if (filename) sdram_free((void *)filename);
        return;
    }
    // 关闭文件
    f_close(&file);

    // 分配内存 - 使用项目的 SDRAM 内存分配
    image_buffers[image_id] = (uint8_t *)sdram_malloc(total_size);
    if (!image_buffers[image_id]) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "内存分配失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        if (filename) sdram_free((void *)filename);
        return;
    }

    // 重新打开文件并完整读取
    res = f_open(&file, filepath, FA_READ);
    if (res != FR_OK) {
        sdram_free(image_buffers[image_id]);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "无法打开文件", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        if (filename) sdram_free((void *)filename);
        return;
    }

    // 读取完整文件
    res = f_read(&file, image_buffers[image_id], total_size, &bytes_read);
    if (res != FR_OK || bytes_read != total_size) {
        f_close(&file);
        sdram_free(image_buffers[image_id]);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "读取文件失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        if (filename) sdram_free((void *)filename);
        return;
    }

    // 关闭文件
    f_close(&file);

    // 保存文件名用于保存/打开工程
    if (filename) {
        strncpy(image_filenames[image_id], filename, 255);
        image_filenames[image_id][255] = '\0';
    }

    // 释放文件名内存
    if (filename) sdram_free((void *)filename);

    // 创建图片描述符
    image_structs[image_id] = (lv_img_dsc_t *)sdram_malloc(sizeof(lv_img_dsc_t));
    if (!image_structs[image_id]) {
        sdram_free(image_buffers[image_id]);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "内存分配失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    // 初始化图片描述符 - 与Logo保持一致
    image_structs[image_id]->header.always_zero = 0;
    image_structs[image_id]->header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
    image_structs[image_id]->header.w = width;
    image_structs[image_id]->header.h = height;
    image_structs[image_id]->header.reserved = 0;
    image_structs[image_id]->data_size = data_size;
    image_structs[image_id]->data = image_buffers[image_id] + 4; // 跳过4字节文件头

    // 保存全局指针
    current_image_buffer = image_buffers[image_id];
    current_img_dsc = image_structs[image_id];

    // 创建遮罩层
    image_overlay = lv_obj_create(thinking_screen);
    lv_obj_set_size(image_overlay, lv_obj_get_width(thinking_screen), lv_obj_get_height(thinking_screen));
    lv_obj_set_pos(image_overlay, 0, 0);
    lv_obj_set_style_bg_color(image_overlay, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(image_overlay, LV_OPA_50, 0);
    lv_obj_add_flag(image_overlay, LV_OBJ_FLAG_CLICKABLE);

    // 创建预览图像
    image_preview = lv_img_create(image_overlay);
    lv_img_set_src(image_preview, image_structs[image_id]);

    // 设置图片尺寸
    lv_obj_set_size(image_preview, image_structs[image_id]->header.w, image_structs[image_id]->header.h);

    // 启用硬件裁剪
    lv_obj_set_style_clip_corner(image_preview, true, 0);

    // 设置初始缩放比例为1.0
    image_scale = 1.0f;
    lv_obj_set_style_transform_zoom(image_preview, (lv_coord_t)(256 * image_scale), 0);

    // 设置图片的样式 - 透明度处理
    lv_obj_set_style_opa(image_preview, LV_OPA_COVER, 0);

    // 计算画布中心位置并设置（居中显示）
    int canvas_w = lv_obj_get_width(thinking_screen);
    int canvas_h = lv_obj_get_height(thinking_screen);
    int img_w = image_structs[image_id]->header.w;
    int img_h = image_structs[image_id]->header.h;
		image_id = 0;
		while(image_id < 5 && image_buffers[image_id] != NULL){
			  ++image_id;
		}
    lv_obj_set_pos(image_preview, (canvas_w - img_w) / 2, (canvas_h - img_h) / 2);

    // 添加拖动事件
    lv_obj_add_event_cb(image_preview, image_drag_start_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(image_preview, image_drag_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(image_preview, image_drag_end_cb, LV_EVENT_RELEASED, NULL);

    // 创建确定按钮
    image_confirm_btn = lv_btn_create(image_overlay);
    lv_obj_set_size(image_confirm_btn, 120, 60);
    lv_obj_align(image_confirm_btn, LV_ALIGN_BOTTOM_LEFT, 30, -30);
    lv_obj_t *confirm_label = lv_label_create(image_confirm_btn);
    lv_label_set_text(confirm_label, "确定");
    lv_obj_set_style_text_font(confirm_label, &chinese_font_24, 0);
    lv_obj_center(confirm_label);
    lv_obj_add_event_cb(image_confirm_btn, image_confirm_cb, LV_EVENT_CLICKED, NULL);

    // 创建取消按钮
    image_cancel_btn = lv_btn_create(image_overlay);
    lv_obj_set_size(image_cancel_btn, 120, 60);
    lv_obj_align(image_cancel_btn, LV_ALIGN_BOTTOM_LEFT, 170, -30);
    lv_obj_t *cancel_label = lv_label_create(image_cancel_btn);
    lv_label_set_text(cancel_label, "取消");
    lv_obj_set_style_text_font(cancel_label, &chinese_font_24, 0);
    lv_obj_center(cancel_label);
    lv_obj_add_event_cb(image_cancel_btn, image_cancel_edit_cb, LV_EVENT_CLICKED, NULL);

    // 关闭文件对话框
    if (file_dialog) {
        lv_obj_del_async(file_dialog);
    }
		
}



// 确认按钮回调
void image_confirm_cb(lv_event_t *e) {
    if (!image_preview || !current_img_dsc) return;

    // 将图片移动到 mindmap_container
    int x = lv_obj_get_x(image_preview);
    int y = lv_obj_get_y(image_preview);

    // 创建新的图片对象
    lv_obj_t *final_image = lv_img_create(mindmap_container);
    lv_img_set_src(final_image, current_img_dsc);

    // 设置图片尺寸 - 关键修复！
    lv_obj_set_size(final_image, current_img_dsc->header.w, current_img_dsc->header.h);

    // 设置图片位置
    lv_obj_set_pos(final_image, x, y);

    // 启用硬件裁剪
    lv_obj_set_style_clip_corner(final_image, true, 0);

    // 设置图片透明度
    lv_obj_set_style_opa(final_image, LV_OPA_COVER, 0);

    // 设置图片可点击
    lv_obj_add_flag(final_image, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(final_image, LV_OBJ_FLAG_ADV_HITTEST);

    // 添加拖动事件 - 与预览图片一致，按下即拖
    lv_obj_add_event_cb(final_image, image_drag_start_cb, LV_EVENT_PRESSED, final_image);
    lv_obj_add_event_cb(final_image, image_drag_cb, LV_EVENT_PRESSING, final_image);
    lv_obj_add_event_cb(final_image, image_drag_end_cb, LV_EVENT_RELEASED, final_image);

    // 添加长按事件 - 显示删除菜单
    lv_obj_add_event_cb(final_image, image_long_press_cb, LV_EVENT_LONG_PRESSED, final_image);

    // 设置用户数据为current_img_dsc（所有权转移给图片对象）
    lv_obj_set_user_data(final_image, current_img_dsc);

    // 将图片放置在最下层
    lv_obj_move_to_index(final_image, 0);

    // 记录图片对象引用，用于保存/打开工程
    for (int i = 0; i < 5; i++) {
        if (image_buffers[i] == current_image_buffer) {
            image_objects[i] = final_image;
            break;
        }
    }

    // 强制刷新画布
    lv_obj_invalidate(mindmap_container);

    // 保存遮罩层指针
    lv_obj_t *overlay_to_delete = image_overlay;

    // 清理编辑模式：图片数据所有权已转移，所以不再需要清理
    image_overlay = NULL;
    image_preview = NULL;
    image_confirm_btn = NULL;
    image_cancel_btn = NULL;
    // 重要：不清除 current_img_dsc 和 current_image_buffer
    // 这些内存现在由插入的图片对象拥有，在图片被删除时释放
    image_scale = 1.0f;

    // 删除遮罩层
    if (overlay_to_delete) {
        lv_obj_del_async(overlay_to_delete);
    }
}

// 取消编辑回调
void image_cancel_edit_cb(lv_event_t *e) {
    cleanup_image_edit();
}

// 清理图片编辑
void cleanup_image_edit(void) {
    // 释放内存
    if (current_img_dsc) {
        if (current_image_buffer) {
            sdram_free(current_image_buffer);
        }
        sdram_free(current_img_dsc);
    }
    
    // 保存遮罩层指针
    lv_obj_t *overlay_to_delete = image_overlay;
    
    // 重置指针
    image_preview = NULL;
    image_overlay = NULL;
    image_confirm_btn = NULL;
    image_cancel_btn = NULL;
    current_image_buffer = NULL;
    current_img_dsc = NULL;
    image_scale = 1.0f;
    
    // 删除对象
    if (overlay_to_delete) {
        lv_obj_del_async(overlay_to_delete);
    }
}

// 图片拖动相关变量
static bool image_dragging = false;
static int image_drag_start_x = 0;
static int image_drag_start_y = 0;
static bool delete_menu_showing = false;

// 图片拖动开始回调
void image_drag_start_cb(lv_event_t *e) {
    // 如果正在显示删除菜单，不允许拖动
    if (delete_menu_showing) return;

    lv_obj_t *target = lv_event_get_target(e);
    if (!target) return;

    image_dragging = true;

    // 获取触摸位置
    lv_indev_t *indev = lv_event_get_indev(e);
    if (indev) {
        lv_point_t point;
        lv_indev_get_point(indev, &point);
        image_drag_start_x = point.x;
        image_drag_start_y = point.y;
    }
}

// 图片拖动过程回调
void image_drag_cb(lv_event_t *e) {
    if (!image_dragging) return;

    // 获取目标对象（可能是预览图片或固定后的图片）
    lv_obj_t *target = lv_event_get_target(e);
    if (!target) return;

    // 获取触摸位置
    lv_indev_t *indev = lv_event_get_indev(e);
    if (indev) {
        lv_point_t point;
        lv_indev_get_point(indev, &point);

        // 计算拖动偏移
        int dx = point.x - image_drag_start_x;
        int dy = point.y - image_drag_start_y;

        // 获取当前对象位置
        int current_x = lv_obj_get_x(target);
        int current_y = lv_obj_get_y(target);

        // 计算新位置
        int new_x = current_x + dx;
        int new_y = current_y + dy;

        // 更新图片位置
        lv_obj_set_pos(target, new_x, new_y);

        // 更新拖动起点
        image_drag_start_x = point.x;
        image_drag_start_y = point.y;
    }
}

// 图片拖动结束回调
void image_drag_end_cb(lv_event_t *e) {
    image_dragging = false;
}

// 图片长按事件回调
void image_long_press_cb(lv_event_t *e) {
    // 如果已经在显示删除菜单，不重复显示
    if (delete_menu_showing) return;
    
    lv_obj_t *img = lv_event_get_target(e);
    if (!img) return;
    
    delete_menu_showing = true;
    
    // 获取当前活动屏幕
    lv_obj_t *current_screen = lv_scr_act();
    
    // 创建一个容器来容纳按钮
    lv_obj_t *btn_container = lv_obj_create(mindmap_container);
    lv_obj_set_size(btn_container, 350, 80);
    
    // 获取图片位置
    int img_x = lv_obj_get_x(img);
    int img_y = lv_obj_get_y(img);
    int img_width = lv_obj_get_width(img);
    int img_height = lv_obj_get_height(img);
    
    // 设置按钮容器位置
    lv_obj_set_x(btn_container, img_x + img_width / 2 - 175);
    lv_obj_set_y(btn_container, img_y - 110);
    lv_obj_set_style_bg_color(btn_container, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(btn_container, 2, 0);
    lv_obj_set_style_border_color(btn_container, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(btn_container, 10, 0);
    lv_obj_add_flag(btn_container, LV_OBJ_FLAG_CLICKABLE); // 防止点击穿透
    
    // 创建删除按钮
    lv_obj_t *delete_btn = lv_btn_create(btn_container);
    lv_obj_set_size(delete_btn, 150, 60);
    lv_obj_align(delete_btn, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_t *delete_label = lv_label_create(delete_btn);
    lv_label_set_text(delete_label, "删除图片");
    lv_obj_set_style_text_font(delete_label, &chinese_font_24, 0);
    lv_obj_center(delete_label);
    
    // 创建取消按钮
    lv_obj_t *cancel_btn = lv_btn_create(btn_container);
    lv_obj_set_size(cancel_btn, 150, 60);
    lv_obj_align(cancel_btn, LV_ALIGN_RIGHT_MID, -20, 0);
    lv_obj_t *cancel_label = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_label, "取消");
    lv_obj_set_style_text_font(cancel_label, &chinese_font_24, 0);
    lv_obj_center(cancel_label);
    
    // 添加回调
    lv_obj_add_event_cb(delete_btn, image_delete_cb, LV_EVENT_CLICKED, img);
    lv_obj_add_event_cb(cancel_btn, cancel_button_cb, LV_EVENT_CLICKED, NULL);
}

// 图片删除回调
void image_delete_cb(lv_event_t *e) {
    lv_obj_t *img = (lv_obj_t *)lv_event_get_user_data(e);
    if (!img) return;
    
    // 获取按钮和父容器
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *parent = NULL;
    if (btn) {
        parent = lv_obj_get_parent(btn);
    }
    
    // 释放图片数据内存
    lv_img_dsc_t *img_dsc = (lv_img_dsc_t *)lv_obj_get_user_data(img);
		int id = 0;
		for(id = 0; id < 5; ++id){
		  	if(image_structs[id] == img_dsc){
					  break;
				}
		}
    if (img_dsc) {
        // 释放像素数据缓冲区 (img_dsc->data 指向 image_buffer + 4)
        if (img_dsc->data) {
            uint8_t *image_buffer = (uint8_t *)img_dsc->data - 4;
            sdram_free(image_buffer);
        }
        // 释放图片描述符
        sdram_free(img_dsc);
				image_buffers[id] = NULL;
				image_structs[id] = NULL;
				image_filenames[id][0] = '\0';
				image_objects[id] = NULL;
				image_id = id;
    }
    
    // 删除图片
    lv_obj_del_async(img);
    image_preview = NULL;
    
    // 清除删除菜单状态
    delete_menu_showing = false;
    
    // 延迟删除按钮容器，避免在事件处理中删除对象
    if (parent) {
        lv_obj_del_async(parent);
    }
}

// 取消按钮回调
void cancel_button_cb(lv_event_t *e) {
    // 清除删除菜单状态
    delete_menu_showing = false;
    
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

// 删除按钮回调
void delete_button_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;
    
    // 检查是否是根节点
    if (node == root_node) {
        // 弹出提示：根节点无法被删除
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "提示", "根节点无法被删除", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        
        // 获取按钮和父容器
        lv_obj_t *btn = lv_event_get_target(e);
        lv_obj_t *parent = NULL;
        if (btn) {
            parent = lv_obj_get_parent(btn);
        }
        
        // 延迟删除按钮容器，避免在事件处理中删除对象
        if (parent) {
            lv_obj_del_async(parent);
        }
        
        return;
    }
    
    // 获取按钮和父容器
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *parent = NULL;
    if (btn) {
        parent = lv_obj_get_parent(btn);
    }
    
    // 删除节点
    delete_node(node);
    
    // 延迟删除按钮容器，避免在事件处理中删除对象
    if (parent) {
        lv_obj_del_async(parent);
    }
}

// 连线标签单击超时回调
static void mindmap_label_timer_cb(lv_timer_t *t) {
    line_label_click_count = 0;
    line_label_click_timer = NULL;
    lv_timer_del(t);
}

// 连线标签双击事件回调
static void mindmap_line_label_click_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;

    if (code == LV_EVENT_CLICKED) {
        // 防止重复进入编辑状态
        if (editing_line_label && editing_line_label == node->parent_line_label) return;

        // 如果点击的是不同的标签，重置计数
        static lv_obj_t *last_clicked_label = NULL;
        if (node->parent_line_label != last_clicked_label) {
            line_label_click_count = 0;
            last_clicked_label = node->parent_line_label;
        }

        line_label_click_count++;
        if (line_label_click_count == 1) {
            if (line_label_click_timer) lv_timer_del(line_label_click_timer);
            line_label_click_timer = lv_timer_create(mindmap_label_timer_cb, 300, NULL);
        } else if (line_label_click_count >= 2) {
            // 双击编辑
            line_label_click_count = 0;
            if (line_label_click_timer) {
                lv_timer_del(line_label_click_timer);
                line_label_click_timer = NULL;
            }

            if (!node->parent_line_label) return;

            editing_line_label = node->parent_line_label;
            editing_line_label_node = node;

            // 显示文本框编辑
            if (!editing_textarea) {
                editing_textarea = lv_textarea_create(thinking_screen);
            }
            // 移除之前可能附加的组件编辑事件回调
            lv_obj_clear_flag(editing_textarea, LV_OBJ_FLAG_HIDDEN);

            // 获取标签位置
            int lx = lv_obj_get_x(node->parent_line_label);
            int ly = lv_obj_get_y(node->parent_line_label);
            lv_obj_set_pos(editing_textarea, lx - 60, ly - 20);

            lv_textarea_set_text(editing_textarea, lv_label_get_text(node->parent_line_label));
            lv_obj_set_style_text_font(editing_textarea, &chinese_font_24, 0);

            // 显示键盘（已关联中文输入法）
            lv_keyboard_set_textarea(thinking_keyboard, editing_textarea);
            lv_obj_clear_flag(thinking_keyboard, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(thinking_pinyin_ime, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_state(editing_textarea, LV_STATE_FOCUSED);
        }
    }
}

// 绘制连线（含中点标签）
// label_text: 标签初始文本，为NULL时使用默认"..."
lv_obj_t *draw_connection(lv_obj_t *parent, int x1, int y1, int x2, int y2, lv_obj_t **label_out, const char *label_text) {
    static lv_style_t line_style;
    static int style_init = 0;
    if (!style_init) {
        lv_style_init(&line_style);
        lv_style_set_line_width(&line_style, 2);
        lv_style_set_line_color(&line_style, lv_color_hex(0x000000));
        style_init = 1;
    }

    lv_obj_t *line = lv_line_create(parent);
    // 动态分配内存来保存点数据，这样不会被释放
    lv_point_t *points = (lv_point_t *)sdram_malloc(2 * sizeof(lv_point_t));
    points[0].x = x1;
    points[0].y = y1;
    points[1].x = x2;
    points[1].y = y2;
    lv_line_set_points(line, points, 2);
    lv_obj_add_style(line, &line_style, 0);
    // 根据当前缩放比例设置连线宽度
    int scaled_line_width = (int)(2 * current_scale);
    if (scaled_line_width < 1) scaled_line_width = 1;
    lv_obj_set_style_line_width(line, scaled_line_width, 0);
    // 将连线移到最底层，这样节点会显示在连线上方
    lv_obj_move_to_index(line, 0);

    // 创建中点标签
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, (label_text && label_text[0]) ? label_text : "...");
    // 设置字体和文字颜色（确保中文文本正常显示）
    lv_obj_set_style_text_font(label, &chinese_font_24, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x000000), 0);
    // 透明无框样式
    lv_obj_set_style_bg_opa(label, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(label, 0, 0);
    lv_obj_set_style_pad_all(label, 2, 0);
    // 可点击
    lv_obj_add_flag(label, LV_OBJ_FLAG_CLICKABLE);
    // 设置标签位置到连线中心（考虑标签自身尺寸）
    int mid_x = (x1 + x2) / 2;
    int mid_y = (y1 + y2) / 2;
    lv_obj_set_pos(label, mid_x - lv_obj_get_width(label) / 2, mid_y - lv_obj_get_height(label) / 2);

    if (label_out) *label_out = label;
    return line;
}

// 更新节点连接（含中点标签更新），保留已编辑的标签文本
void update_node_connections(Node *node) {
    if (!node) return;

    // 删除所有子节点的连线和标签
    for (int i = 0; i < node->child_count; i++) {
        if (node->children[i]) {
            // 保存旧标签文本（在删除前）
            char saved_text[256] = "";
            if (node->child_line_labels[i]) {
                const char *old_text = lv_label_get_text(node->child_line_labels[i]);
                if (old_text && strcmp(old_text, "...") != 0) {
                    strncpy(saved_text, old_text, sizeof(saved_text) - 1);
                }
            }

            // 防止 editing_line_label 指向即将被删除的标签
            if (editing_line_label && editing_line_label_node == node->children[i]) {
                editing_line_label = NULL;
                editing_line_label_node = NULL;
            }			


            // 删除原有连线
            if (node->child_lines[i]) {
                lv_obj_del(node->child_lines[i]);
                node->child_lines[i] = NULL;
            }
            // 删除原有标签
            if (node->child_line_labels[i]) {
                lv_obj_del(node->child_line_labels[i]);
                node->child_line_labels[i] = NULL;
            }
            // 生成新的与子节点的连线和标签，直接传入保存的文本
            node->child_lines[i] = draw_connection(mindmap_container, node->x, node->y, node->children[i]->x, node->children[i]->y, &node->child_line_labels[i], saved_text[0] ? saved_text : NULL);

            // 更新子节点的父连线和标签
            if (node->children[i]->parent_line) {
                node->children[i]->parent_line = node->child_lines[i];
            }
            node->children[i]->parent_line_label = node->child_line_labels[i];
            if (node->child_line_labels[i]) {
                lv_obj_add_event_cb(node->child_line_labels[i], mindmap_line_label_click_cb, LV_EVENT_CLICKED, node->children[i]);
            }
        }
    }

    // 如果有父节点，删除原有连线和标签并生成新的
    if (node->parent) {
        for (int i = 0; i < node->parent->child_count; i++) {
            if (node->parent->children[i] == node) {
                // 保存旧标签文本（在删除前）
                char saved_text[256] = "";
                if (node->parent->child_line_labels[i]) {
                    const char *old_text = lv_label_get_text(node->parent->child_line_labels[i]);
                    if (old_text && strcmp(old_text, "...") != 0) {
                        strncpy(saved_text, old_text, sizeof(saved_text) - 1);
                    }
                }

                // 防止 editing_line_label 指向即将被删除的标签
                if (editing_line_label && editing_line_label_node == node) {
                    editing_line_label = NULL;
                    editing_line_label_node = NULL;
                }
                // 删除原有连线
                if (node->parent->child_lines[i]) {
                    lv_obj_del(node->parent->child_lines[i]);
                    node->parent->child_lines[i] = NULL;
                }
                // 删除原有标签
                if (node->parent->child_line_labels[i]) {
                    lv_obj_del(node->parent->child_line_labels[i]);
                    node->parent->child_line_labels[i] = NULL;
                }
                // 生成新的与父节点的连线和标签，直接传入保存的文本
                node->parent->child_lines[i] = draw_connection(mindmap_container, node->parent->x, node->parent->y, node->x, node->y, &node->parent->child_line_labels[i], saved_text[0] ? saved_text : NULL);

                node->parent_line = node->parent->child_lines[i];
                node->parent_line_label = node->parent->child_line_labels[i];
                if (node->parent->child_line_labels[i]) {
                    lv_obj_add_event_cb(node->parent->child_line_labels[i], mindmap_line_label_click_cb, LV_EVENT_CLICKED, node);
                }
                break;
            }
        }
    }
}

// 递归刷新所有连线和标签的位置/角度（保留标签文本，不删除重建）
void refresh_all_connection_positions(Node *node) {
    if (!node) return;

    int scaled_line_width = (int)(2 * current_scale);
    if (scaled_line_width < 1) scaled_line_width = 1;

    // 更新与父节点的连线端点、线宽、标签位置和角度
    if (node->parent && node->parent_line) {
        lv_point_t parent_pts[2];
        parent_pts[0].x = node->parent->x;
        parent_pts[0].y = node->parent->y;
        parent_pts[1].x = node->x;
        parent_pts[1].y = node->y;
        lv_line_set_points(node->parent_line, parent_pts, 2);
        lv_obj_set_style_line_width(node->parent_line, scaled_line_width, 0);

        if (node->parent_line_label) {
            int mid_x = (node->parent->x + node->x) / 2;
            int mid_y = (node->parent->y + node->y) / 2;
            lv_obj_set_pos(node->parent_line_label, mid_x - lv_obj_get_width(node->parent_line_label) / 2, mid_y - lv_obj_get_height(node->parent_line_label) / 2);
        }
    }

    // 更新与所有子节点的连线端点、线宽、标签位置和角度
    for (int i = 0; i < node->child_count; i++) {
        if (node->children[i] && node->child_lines[i]) {
            lv_point_t child_pts[2];
            child_pts[0].x = node->x;
            child_pts[0].y = node->y;
            child_pts[1].x = node->children[i]->x;
            child_pts[1].y = node->children[i]->y;
            lv_line_set_points(node->child_lines[i], child_pts, 2);
             lv_obj_set_style_line_width(node->child_lines[i], scaled_line_width, 0);

            if (node->child_line_labels[i]) {
                int mid_x = (node->x + node->children[i]->x) / 2;
                int mid_y = (node->y + node->children[i]->y) / 2;
                lv_obj_set_pos(node->child_line_labels[i], mid_x - lv_obj_get_width(node->child_line_labels[i]) / 2, mid_y - lv_obj_get_height(node->child_line_labels[i]) / 2);
            }
        }
    }

    // 递归处理子节点
    for (int i = 0; i < node->child_count; i++) {
        refresh_all_connection_positions(node->children[i]);
    }
}

// 调整节点大小
void adjust_node_size(Node *node) {
    if (!node) return;

    // 获取文本长度
    const char *text = lv_label_get_text(node->label);
    int text_length = strlen(text);
    
    // 计算新的宽度（最小宽度为NODE_WIDTH）
    int new_width = NODE_WIDTH;
    if (text_length > 4) {
        new_width = NODE_WIDTH + (text_length - 4) * 15;
    }
    
    // 设置新的大小
    lv_obj_set_size(node->node, new_width, NODE_HEIGHT);
    
    // 重新定位节点
    lv_obj_set_pos(node->node, node->x - new_width/2, node->y - NODE_HEIGHT/2);
    
    // 调整子节点位置
    adjust_child_positions(node);
    
    // 更新连接
    update_node_connections(node);
}

// 调整子节点位置
void adjust_child_positions(Node *node) {
    if (!node) return;
    
    // 计算子节点的起始位置，考虑当前缩放比例
    int child_x = node->x + (int)(HORIZONTAL_SPACING * current_scale);
    int start_y = node->y - (int)((node->child_count * VERTICAL_SPACING / 2) * current_scale);
    
    // 更新子节点位置
    for (int i = 0; i < node->child_count; i++) {
        if (node->children[i]) {
            Node *child = node->children[i];
            child->x = child_x;
            child->y = start_y + (int)(i * VERTICAL_SPACING * current_scale);
            lv_obj_set_pos(child->node, child->x - lv_obj_get_width(child->node)/2, child->y - lv_obj_get_height(child->node)/2);
        }
    }
}

// 创建节点
Node *create_node(lv_obj_t *parent, int x, int y, const char *text, int level, Node *parent_node) {
    Node *node = (Node *)sdram_malloc(sizeof(Node));
    if (!node) return NULL;
    
    // 初始化节点
    node->parent = parent_node;
    node->level = level;
    node->child_count = 0;
    node->children_capacity = 10; // 初始容量为10
    node->parent_line = NULL;
    node->parent_line_label = NULL;
    // 动态分配子节点数组
    node->children = (Node **)sdram_malloc(node->children_capacity * sizeof(Node *));
    node->child_lines = (lv_obj_t **)sdram_malloc(node->children_capacity * sizeof(lv_obj_t *));
    node->child_line_labels = (lv_obj_t **)sdram_malloc(node->children_capacity * sizeof(lv_obj_t *));
    // 初始化数组元素为NULL
    for (int i = 0; i < node->children_capacity; i++) {
        node->children[i] = NULL;
        node->child_lines[i] = NULL;
        node->child_line_labels[i] = NULL;
    }
    
    // 创建节点容器
    node->node = lv_obj_create(parent);
    // 根据当前缩放比例设置节点大小
    int scaled_width = (int)(NODE_WIDTH * current_scale);
    int scaled_height = (int)(NODE_HEIGHT * current_scale);
    lv_obj_set_size(node->node, scaled_width, scaled_height);
    lv_obj_set_pos(node->node, x - scaled_width/2, y - scaled_height/2);
    lv_obj_set_style_radius(node->node, 10, 0);
    lv_obj_set_style_bg_color(node->node, lv_color_hex(0xFFFFFF), 0);
    // 根据当前缩放比例设置边框宽度
    int scaled_border = (int)(2 * current_scale);
    if (scaled_border < 1) scaled_border = 1;
    lv_obj_set_style_border_width(node->node, scaled_border, 0);
    lv_obj_set_style_border_color(node->node, lv_color_hex(0x000000), 0);
    
    // 创建标签
    node->label = lv_label_create(node->node);
    lv_label_set_text(node->label, text);
    // 根据当前缩放比例设置字体大小
    // 这里简化处理，实际应该根据缩放因子选择合适的字体
    // 由于LVGL的字体是固定大小的，这里我们保持字体不变，但在实际应用中可能需要不同大小的字体
    lv_obj_set_style_text_font(node->label, &chinese_font_24, 0);
    lv_obj_center(node->label);
    
    // 保存位置
    node->x = x;
    node->y = y;
    
    // 添加点击事件（包括按下和释放事件）
    lv_obj_add_event_cb(node->node, node_click_cb, LV_EVENT_ALL, node);
    
    // 添加长按事件
    //lv_obj_add_event_cb(node->node, node_long_press_cb, LV_EVENT_LONG_PRESSED, node);
    
    // 添加拖动事件
    lv_obj_add_event_cb(node->node, node_drag_start_cb, LV_EVENT_PRESSED, node);
    lv_obj_add_event_cb(node->node, node_drag_cb, LV_EVENT_PRESSING, node);
    lv_obj_add_event_cb(node->node, node_drag_end_cb, LV_EVENT_RELEASED, node);

    return node;
}

// BMP文件头结构

typedef __packed struct {
    uint16_t type;           // BM标识
    uint32_t size;           // 文件大小
    uint16_t reserved1;      // 保留
    uint16_t reserved2;      // 保留
    uint32_t offset;         // 数据偏移

//} BMPFileHeader;

//typedef struct {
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
} BMPInfoHeader;

typedef struct {
    uint16_t type;           // BM标识
    uint32_t size;           // 文件大小
    uint16_t reserved1;      // 保留
    uint16_t reserved2;      // 保留
    uint32_t offset;         // 数据偏移

//} BMPFileHeader;

//typedef struct {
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


uint8_t *bmp_buffer;
lv_img_dsc_t bmp_show_struct;
uint8_t *bmp_show_buffer;
lv_obj_t *bmp_show;
// 导出画布为BMP格式
void export_canvas_cb(lv_event_t *e) {
    if (!mindmap_container) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "思维导图容器不存在", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    // 获取画布尺寸
    int32_t width = lv_obj_get_width(mindmap_container);
    int32_t height = lv_obj_get_height(mindmap_container);

    // 检查尺寸是否合理
    if (width <= 0 || height <= 0 || width > 1024 || height > 600) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "画布尺寸无效", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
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
        return;
    }

    // 分配BMP缓冲区
    uint8_t *bmp_buffer_nopack = (uint8_t *)sdram_malloc(file_size);
		uint8_t *bmp_buffer = (uint8_t *)sdram_malloc(file_size);
    if (!bmp_buffer) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "内存分配失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    // 填充BMP文件头
    BMPInfoHeader_nopack *file_header_nopack = (BMPInfoHeader_nopack *)bmp_buffer_nopack;
    file_header_nopack->type = 0x4D42;  // BM
    file_header_nopack->size = file_size;
    file_header_nopack->reserved1 = 0;
    file_header_nopack->reserved2 = 0;
    file_header_nopack->offset = sizeof(BMPInfoHeader);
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
		
		uint32_t snapshot_buf_size = lv_snapshot_buf_size_needed(mindmap_container, LV_IMG_CF_TRUE_COLOR);
		static lv_obj_t *test_label;
		test_label = lv_label_create(thinking_screen);
		lv_label_set_text_fmt(test_label, "%d %d", snapshot_buf_size, image_size);
    uint8_t *snapshot_buf_nopack = bmp_buffer_nopack + sizeof(BMPInfoHeader_nopack);
    lv_img_dsc_t snapshot;
    lv_res_t res = lv_snapshot_take_to_buf(mindmap_container, LV_IMG_CF_TRUE_COLOR, &snapshot, snapshot_buf_nopack, snapshot_buf_size);
    if (res != LV_RES_OK) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "截取画布失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
    }
		
		memcpy(bmp_buffer, bmp_buffer_nopack, 2);
		for(int i = 2; i <= 64; i += 2){
			  memcpy(bmp_buffer + i, bmp_buffer_nopack + i + 2, 2);
		}
		memcpy(bmp_buffer + sizeof(BMPInfoHeader_nopack), bmp_buffer_nopack + sizeof(BMPInfoHeader_nopack), image_size);
    // 释放快照内存
    //lv_snapshot_free(&snapshot);

    // 获取当前时间戳
    uint32_t timestamp = lv_tick_get();

    // 生成文件名（使用时间戳）
    char filename[64];
    sprintf(filename, "0:/%d.bmp", timestamp);

    // 写入文件
    FIL file;
    FRESULT fres = f_open(&file, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (fres != FR_OK) {
        sdram_free(bmp_buffer);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "无法创建文件", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    UINT bytes_written;
    fres = f_write(&file, bmp_buffer, file_size, &bytes_written);
    f_close(&file);
		
		/*bmp_show = lv_img_create(thinking_screen);

	  bmp_show_buffer = sdram_malloc(file_size); //free !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	  read_file_to_array(filename, logo_buffer, file_size);
	  bmp_show_struct.header.always_zero = 0;
		bmp_show_struct.header.cf = LV_IMG_CF_TRUE_COLOR;
		bmp_show_struct.header.w = 1024;
		bmp_show_struct.header.h = 600;
		bmp_show_struct.header.reserved = 0;
		bmp_show_struct.data_size = image_size;
		bmp_show_struct.data = snapshot_buf;
	  lv_img_set_src(logo, &bmp_show_struct);*/

    // 释放内存
    sdram_free(bmp_buffer);

    if (fres != FR_OK || bytes_written != file_size) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "写入文件失败", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    // 显示成功消息
    char success_msg[128];
    sprintf(success_msg, "导出成功：%s", filename);
    lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "成功", success_msg, NULL, true);
    lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
    lv_obj_center(msg_box);
}

// 工程文件头
typedef struct {
    uint32_t magic;      // 标识 "MIND"
    uint32_t version;    // 版本号
    uint32_t node_count; // 节点数量
    uint32_t image_count; // 图片数量
} ProjectHeader;

// 节点数据
typedef struct {
    int32_t x;
    int32_t y;
    int32_t level;
    int32_t child_count;
    int32_t text_len;
    int32_t line_label_len; // 父连线标签文本长度（含结束符，0表示无标签）
} NodeData;

// 获取节点文本
static void get_node_text(Node *node, char *buf, int max_len) {
    if (!node || !node->label) {
        buf[0] = '\0';
        return;
    }
    const char *text = lv_label_get_text(node->label);
    int len = strlen(text);
    if (len >= max_len) len = max_len - 1;
    strncpy(buf, text, len);
    buf[len] = '\0';
}

// 递归保存节点（含连线标签文本）
static void save_node_recursive(Node *node, FIL *file, uint32_t *node_count) {
    if (!node) return;

    (*node_count)++;

    // 保存节点数据
    NodeData node_data;
    node_data.x = node->x;
    node_data.y = node->y;
    node_data.level = node->level;
    node_data.child_count = node->child_count;

    char text[256];
    get_node_text(node, text, sizeof(text));
    node_data.text_len = strlen(text) + 1;

    // 父连线标签文本
    char line_label_text[256] = "...";
    if (node->parent_line_label) {
        const char *lt = lv_label_get_text(node->parent_line_label);
        if (lt) {
            strncpy(line_label_text, lt, 255);
            line_label_text[255] = '\0';
        }
    }
    node_data.line_label_len = strlen(line_label_text) + 1;

    f_write(file, &node_data, sizeof(NodeData), NULL);
    f_write(file, text, node_data.text_len, NULL);
    f_write(file, line_label_text, node_data.line_label_len, NULL);

    // 递归保存子节点
    for (int i = 0; i < node->child_count; i++) {
        if (node->children[i]) {
            save_node_recursive(node->children[i], file, node_count);
        }
    }
}

// 保存工程
void save_project_cb(lv_event_t *e) {
    if (!root_node) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "提示", "没有内容可保存", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    // 生成文件名
    uint32_t timestamp = lv_tick_get();
    char filename[64];
    sprintf(filename, "0:/工程_%08lu.mind", timestamp);

    // 打开文件
    FIL file;
    FRESULT res = f_open(&file, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "无法创建文件", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        return;
    }

    // 写入文件头
    ProjectHeader header;
    header.magic = 0x4D494E44; // "MIND"
    header.version = 2;
    header.node_count = 0;
    header.image_count = 0;
    f_write(&file, &header, sizeof(ProjectHeader), NULL);

    // 递归保存所有节点
    save_node_recursive(root_node, &file, &header.node_count);

    // 保存图片信息
    for (int i = 0; i < 5; i++) {
        if (image_buffers[i] != NULL && image_objects[i] != NULL && image_filenames[i][0] != '\0') {
            header.image_count++;
        }
    }
    // 回到文件开头更新节点数量和图片数量
    f_lseek(&file, offsetof(ProjectHeader, node_count));
    f_write(&file, &header.node_count, sizeof(uint32_t), NULL);
    f_write(&file, &header.image_count, sizeof(uint32_t), NULL);
    f_lseek(&file, f_size(&file)); // 跳到文件末尾

    // 写入图片数据
    for (int i = 0; i < 5; i++) {
        if (image_buffers[i] != NULL && image_objects[i] != NULL && image_filenames[i][0] != '\0') {
            int32_t img_x = lv_obj_get_x(image_objects[i]);
            int32_t img_y = lv_obj_get_y(image_objects[i]);
            uint16_t fn_len = strlen(image_filenames[i]) + 1;
            f_write(&file, &img_x, sizeof(int32_t), NULL);
            f_write(&file, &img_y, sizeof(int32_t), NULL);
            f_write(&file, &fn_len, sizeof(uint16_t), NULL);
            f_write(&file, image_filenames[i], fn_len, NULL);
        }
    }

    f_close(&file);

    char success_msg[128];
    sprintf(success_msg, "保存成功：%s", filename);
    lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "成功", success_msg, NULL, true);
    lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
    lv_obj_center(msg_box);
}

// 工程文件选择回调
static void project_file_select_cb(lv_event_t *e) {
    const char *filename = (const char *)lv_event_get_user_data(e);
    
    // 获取按钮和父容器
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *file_dialog = NULL;
    if (btn) {
        // 直接获取列表的父对象作为对话框容器
        file_dialog = lv_obj_get_parent(btn);
        if (file_dialog) {
            file_dialog = lv_obj_get_parent(file_dialog);
        }
    }
    
    // 构建完整路径
    char filepath[256];
    snprintf(filepath, sizeof(filepath), "0:/%s", filename);
    
    // 先清空现有内容
    clear_mindmap();
    
    // 打开文件
    FIL file;
    FRESULT fres = f_open(&file, filepath, FA_READ);
    if (fres != FR_OK) {
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "无法打开文件", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        // 释放文件名内存
        if (filename) sdram_free((void *)filename);
        return;
    }

    // 读取文件头
    ProjectHeader header;
    UINT bytes_read;
    fres = f_read(&file, &header, sizeof(ProjectHeader), &bytes_read);
    if (fres != FR_OK || bytes_read != sizeof(ProjectHeader) || header.magic != 0x4D494E44) {
        f_close(&file);
        lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "文件格式无效", NULL, true);
        lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
        lv_obj_center(msg_box);
        // 释放文件名内存
        if (filename) sdram_free((void *)filename);
        return;
    }

    // 读取并重建节点
    // 兼容版本1（无line_label_len、无图片信息）
    bool is_v1 = (header.version == 1);
    size_t node_data_size = is_v1 ? (sizeof(NodeData) - sizeof(int32_t)) : sizeof(NodeData);

    for (uint32_t i = 0; i < header.node_count; i++) {
        NodeData node_data;
        memset(&node_data, 0, sizeof(NodeData));
        fres = f_read(&file, &node_data, node_data_size, &bytes_read);
        if (fres != FR_OK || bytes_read != node_data_size) {
            f_close(&file);
            clear_mindmap();
            lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "读取节点失败", NULL, true);
            lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
            lv_obj_center(msg_box);
            if (filename) sdram_free((void *)filename);
            return;
        }

        char text[256];
        fres = f_read(&file, text, node_data.text_len, &bytes_read);
        if (fres != FR_OK || bytes_read != (UINT)node_data.text_len) {
            f_close(&file);
            clear_mindmap();
            lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "错误", "读取文本失败", NULL, true);
            lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
            lv_obj_center(msg_box);
            if (filename) sdram_free((void *)filename);
            return;
        }

        // 读取父连线标签文本（仅v2+）
        char line_label_text[256] = "";
        if (!is_v1 && node_data.line_label_len > 0 && node_data.line_label_len <= 256) {
            fres = f_read(&file, line_label_text, node_data.line_label_len, &bytes_read);
            if (fres != FR_OK || bytes_read != (UINT)node_data.line_label_len) {
                line_label_text[0] = '\0';
            }
        }

        // 创建节点
        if (i == 0) {
            // 第一个节点是根节点
            root_node = create_node(mindmap_container, node_data.x, node_data.y, text, node_data.level, NULL);
        } else {
            // 后续节点作为根节点的子节点
            Node *new_node = create_node(mindmap_container, node_data.x, node_data.y, text, node_data.level, root_node);

            // 添加到父节点
            if (root_node->child_count >= root_node->children_capacity) {
                int new_capacity = root_node->children_capacity * 2;
                Node **new_children = (Node **)sdram_malloc(new_capacity * sizeof(Node *));
                lv_obj_t **new_child_lines = (lv_obj_t **)sdram_malloc(new_capacity * sizeof(lv_obj_t *));
                lv_obj_t **new_child_line_labels = (lv_obj_t **)sdram_malloc(new_capacity * sizeof(lv_obj_t *));

                for (int j = 0; j < root_node->child_count; j++) {
                    new_children[j] = root_node->children[j];
                    new_child_lines[j] = root_node->child_lines[j];
                    new_child_line_labels[j] = root_node->child_line_labels[j];
                }
                for (int j = root_node->child_count; j < new_capacity; j++) {
                    new_children[j] = NULL;
                    new_child_lines[j] = NULL;
                    new_child_line_labels[j] = NULL;
                }

                sdram_free(root_node->children);
                sdram_free(root_node->child_lines);
                sdram_free(root_node->child_line_labels);
                root_node->children = new_children;
                root_node->child_lines = new_child_lines;
                root_node->child_line_labels = new_child_line_labels;
                root_node->children_capacity = new_capacity;
            }

            int index = root_node->child_count;
            root_node->children[index] = new_node;
            root_node->child_count++;
            root_node->child_lines[index] = draw_connection(mindmap_container, root_node->x, root_node->y, new_node->x, new_node->y, &root_node->child_line_labels[index], line_label_text[0] ? line_label_text : NULL);
            new_node->parent_line = root_node->child_lines[index];
            new_node->parent_line_label = root_node->child_line_labels[index];
            if (root_node->child_line_labels[index]) {
                lv_obj_add_event_cb(root_node->child_line_labels[index], mindmap_line_label_click_cb, LV_EVENT_CLICKED, new_node);
            }
        }
    }

    // 读取并恢复图片（仅v2+）
    uint32_t image_count = header.image_count;
    for (uint32_t i = 0; i < image_count; i++) {
        int32_t img_x, img_y;
        uint16_t fn_len;
        fres = f_read(&file, &img_x, sizeof(int32_t), NULL);
        fres = f_read(&file, &img_y, sizeof(int32_t), NULL);
        fres = f_read(&file, &fn_len, sizeof(uint16_t), NULL);
        if (fn_len == 0 || fn_len > 256) continue;

        char img_filename[256];
        fres = f_read(&file, img_filename, fn_len, &bytes_read);
        if (fres != FR_OK || bytes_read != fn_len) continue;
        img_filename[fn_len] = '\0';

        // 打开图片文件
        char img_path[256];
        snprintf(img_path, sizeof(img_path), "0:/%s", img_filename);

        FIL img_file;
        if (f_open(&img_file, img_path, FA_READ) != FR_OK) continue;

        FSIZE_t file_size = f_size(&img_file);
        if (file_size < 4) { f_close(&img_file); continue; }

        // 读取头
        uint8_t header_data[4];
        UINT br;
        f_read(&img_file, header_data, 4, &br);
        uint32_t header_n = header_data[0] | (header_data[1] << 8) | (header_data[2] << 16) | (header_data[3] << 24);
        uint16_t w = (header_n >> 10) & 0x7FF;
        uint16_t h = (header_n >> 21) & 0x7FF;
        uint32_t data_size = (uint32_t)w * (uint32_t)h * 3;
        uint32_t total_size = data_size + 4;

        if (file_size < total_size) { f_close(&img_file); continue; }

        // 找空槽
        int slot = -1;
        for (int s = 0; s < 5; s++) {
            if (image_buffers[s] == NULL) { slot = s; break; }
        }
        if (slot < 0) { f_close(&img_file); continue; }

        image_buffers[slot] = (uint8_t *)sdram_malloc(total_size);
        if (!image_buffers[slot]) { f_close(&img_file); continue; }

        // 回退文件指针到头位置，确保读到完整的文件数据（头+像素）
        f_lseek(&img_file, 0);
        f_read(&img_file, image_buffers[slot], total_size, &br);
        f_close(&img_file);
        strncpy(image_filenames[slot], img_filename, 255);
        image_filenames[slot][255] = '\0';

        image_structs[slot] = (lv_img_dsc_t *)sdram_malloc(sizeof(lv_img_dsc_t));
        if (!image_structs[slot]) {
            sdram_free(image_buffers[slot]);
            image_buffers[slot] = NULL;
            continue;
        }
        image_structs[slot]->header.always_zero = 0;
        image_structs[slot]->header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
        image_structs[slot]->header.w = w;
        image_structs[slot]->header.h = h;
        image_structs[slot]->header.reserved = 0;
        image_structs[slot]->data_size = data_size;
        image_structs[slot]->data = image_buffers[slot] + 4;

        // 创建图片对象
        lv_obj_t *img_obj = lv_img_create(mindmap_container);
        lv_img_set_src(img_obj, image_structs[slot]);
        lv_obj_set_size(img_obj, w, h);
        lv_obj_set_pos(img_obj, img_x, img_y);
        lv_obj_set_style_opa(img_obj, LV_OPA_COVER, 0);
        lv_obj_add_flag(img_obj, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(img_obj, LV_OBJ_FLAG_ADV_HITTEST);
        lv_obj_add_event_cb(img_obj, image_drag_start_cb, LV_EVENT_PRESSED, img_obj);
        lv_obj_add_event_cb(img_obj, image_drag_cb, LV_EVENT_PRESSING, img_obj);
        lv_obj_add_event_cb(img_obj, image_drag_end_cb, LV_EVENT_RELEASED, img_obj);
        lv_obj_add_event_cb(img_obj, image_long_press_cb, LV_EVENT_LONG_PRESSED, img_obj);
        lv_obj_set_user_data(img_obj, image_structs[slot]);
        lv_obj_move_to_index(img_obj, 0);
        image_objects[slot] = img_obj;

        // 更新imag_id到下个可用槽
        image_id = slot + 1;
        if (image_id >= 5) image_id = 0;
    }

    f_close(&file);

    // 释放文件名内存
    if (filename) sdram_free((void *)filename);

    // 关闭文件对话框
    if (file_dialog) {
        lv_obj_del_async(file_dialog);
    }

    lv_obj_t *msg_box = lv_msgbox_create(lv_scr_act(), "成功", "工程已打开", NULL, true);
    lv_obj_set_style_text_font(msg_box, &chinese_font_24, 0);
    lv_obj_center(msg_box);
}

// 打开工程
void open_project_cb(lv_event_t *e) {
    // 显示文件选择对话框
    lv_obj_t *file_dialog = lv_obj_create(lv_scr_act());
    lv_obj_set_size(file_dialog, 800, 600);
    lv_obj_center(file_dialog);
    lv_obj_set_style_bg_color(file_dialog, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(file_dialog, 2, 0);
    lv_obj_set_style_border_color(file_dialog, lv_color_hex(0x000000), 0);
    lv_obj_set_style_radius(file_dialog, 10, 0);
    
    // 添加标题
    lv_obj_t *title = lv_label_create(file_dialog);
    lv_label_set_text(title, "选择工程文件");
    lv_obj_set_style_text_font(title, &chinese_font_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    // 创建文件列表
    lv_obj_t *list = lv_list_create(file_dialog);
    lv_obj_set_size(list, 760, 400);
    lv_obj_align(list, LV_ALIGN_CENTER, 0, 0);
    
    // 使用 FatFs 扫描 SD 卡获取 .mind 文件
    DIR dir;
    FILINFO fno;
    FRESULT res;
    
    // 打开目录
    res = f_opendir(&dir, "0:/");
    if (res == FR_OK) {
        while (1) {
            res = f_readdir(&dir, &fno);
            if (res != FR_OK || fno.fname[0] == 0) break;
            
            // 跳过目录，只处理文件
            if (!(fno.fattrib & AM_DIR)) {
                // 检查是否是 .mind 后缀
                int len = strlen(fno.fname);
                if (len > 5 && strcasecmp(&fno.fname[len - 5], ".mind") == 0) {
                    // 添加到列表
                    lv_obj_t *item = lv_list_add_btn(list, NULL, fno.fname);
                    // 为每个文件名分配内存并添加回调
                    char *fname_copy = (char *)sdram_malloc(strlen(fno.fname) + 1);
                    if (fname_copy) {
                        strcpy(fname_copy, fno.fname);
                        lv_obj_add_event_cb(item, project_file_select_cb, LV_EVENT_CLICKED, fname_copy);
                    }
                }
            }
        }
        f_closedir(&dir);
    }
    
    // 添加取消按钮
    lv_obj_t *cancel_btn = lv_btn_create(file_dialog);
    lv_obj_set_size(cancel_btn, 150, 60);
    lv_obj_align(cancel_btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_t *cancel_label = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_label, "取消");
    lv_obj_set_style_text_font(cancel_label, &chinese_font_24, 0);
    lv_obj_center(cancel_label);
    lv_obj_add_event_cb(cancel_btn, cancel_button_cb, LV_EVENT_CLICKED, NULL);
}
