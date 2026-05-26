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
    
    // 重置编辑节点
    editing_node = NULL;
    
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
            // 如果文本为空，替换为两个空格保持标签可点击
            const char *text = (input_text && input_text[0] != '\0') ? input_text : "  ";
            lv_label_set_text(editing_line_label, text);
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
            // 如果文本为空，替换为两个空格保持标签可点击
            const char *conn_text = (input_text && input_text[0] != '\0') ? input_text : "  ";
            lv_label_set_text(editing_line_label_conn->label, conn_text);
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

	  int w = target->width;
	  int h = target->height;
	  if (w < 1) w = 120;
	  if (h < 1) h = 70;

	  // 绘制开始
	  if(target->type == COMPONENT_RECTANGLE){
		  lv_obj_set_style_border_width(btn, 2, 0);
	}
	else if(target->type == COMPONENT_ROUNDED_RECT){
		  lv_obj_set_style_radius(btn, 15, 0);
		  lv_obj_set_style_border_width(btn, 2, 0);
	}
	else if(target->type == COMPONENT_DIAMOND){
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_line_dsc_t line_dsc;
		  lv_draw_line_dsc_init(&line_dsc);
		  line_dsc.color = lv_color_hex(0x000000);
		  line_dsc.width = 2;
		  lv_point_t p[4] = {{w/2, 0}, {w, h/2}, {w/2, h}, {0, h/2}};
		  for(int i = 0; i < 4; ++i){
			  p[i].x += area.x1;
			  p[i].y += area.y1;
		  }
		  for(int i = 0; i < 4; ++i){
			  lv_draw_line(ctx, &line_dsc, &p[i], &p[(i + 1) % 4]);
		  }
	}
	else if(target->type == COMPONENT_PARALLELOGRAM){
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_line_dsc_t line_dsc;
		  lv_draw_line_dsc_init(&line_dsc);
		  line_dsc.color = lv_color_hex(0x000000);
		  line_dsc.width = 2;
		  lv_point_t p[4] = {{w/4, 0}, {w, 0}, {w*3/4, h}, {0, h}};
		  for(int i = 0; i < 4; ++i){
			  p[i].x += area.x1;
			  p[i].y += area.y1;
		  }
		  for(int i = 0; i < 4; ++i){
			  lv_draw_line(ctx, &line_dsc, &p[i], &p[(i + 1) % 4]);
		  }
	}
	else if(target->type == COMPONENT_TRAPEZOID){
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_line_dsc_t line_dsc;
		  lv_draw_line_dsc_init(&line_dsc);
		  line_dsc.color = lv_color_hex(0x000000);
		  line_dsc.width = 2;
		  lv_point_t p[4] = {{w/4, 0}, {w*3/4, 0}, {w, h}, {0, h}};
		  for(int i = 0; i < 4; ++i){
			  p[i].x += area.x1;
			  p[i].y += area.y1;
		  }
		  for(int i = 0; i < 4; ++i){
			  lv_draw_line(ctx, &line_dsc, &p[i], &p[(i + 1) % 4]);
		  }
	}
	else if(target->type == COMPONENT_CIRCLE){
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
		  lv_area_t area;
		  lv_obj_get_coords(btn, &area);
		  lv_draw_line_dsc_t line_dsc;
		  lv_draw_line_dsc_init(&line_dsc);
		  line_dsc.color = lv_color_hex(0x000000);
		  line_dsc.width = 2;
		  lv_point_t p[7] = {{0, h*3/14}, {w*2/3, h*3/14}, {w*2/3, 0}, {w, h/2}, {w*2/3, h}, {w*2/3, h*11/14}, {0, h*11/14}};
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
        "本软件是基于 LVGL 嵌入式图形库开发的触摸屏离线绘图工具  适配 1024*600 分辨率触控屏 由华中科技大学人工智能启明实验班杨旭昊与查贵凡开发 软件核心搭载思维导图 结构框图双绘图模式 内置 8 种国标规范框图组件 集成 LVGL 中文拼音输入法 支持画布平移 组件拖拽编辑 自动关联连线 SD 卡图片插入编辑等核心能力 同时提供自定义工程文件保存 / 打开 画布 BMP 一键导出功能 操作贴合触控交互习惯 全程响应流畅无卡顿 ", 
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
void container_scroll_cb(lv_event_t *e){
	  lv_obj_t *src = (lv_obj_t *)lv_event_get_user_data(e);
	  lv_obj_add_flag(src, LV_OBJ_FLAG_SCROLLABLE);
}
