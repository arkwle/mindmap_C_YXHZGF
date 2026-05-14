#include "mindset.h"
#include "lvgl.h"

extern Node *root_node;
extern lv_obj_t *mindmap_container;
extern lv_obj_t *editing_textarea;
extern Node *editing_node;
extern lv_obj_t *structure_content;

lv_obj_t *main_screen=NULL;
lv_obj_t *thinking_screen=NULL;
lv_obj_t *structure_screen=NULL;
lv_obj_t *logo=NULL;
uint8_t *logo_buffer=NULL;
lv_img_dsc_t logo_struct;

// 全局中文输入法
lv_obj_t *thinking_pinyin_ime = NULL;
lv_obj_t *structure_pinyin_ime = NULL;
lv_obj_t *thinking_keyboard = NULL;
lv_obj_t *structure_keyboard = NULL;
lv_obj_t *developer_notes_btn = NULL;

// 函数声明
void export_canvas_cb(lv_event_t *e);
void save_project_cb(lv_event_t *e);
void open_project_cb(lv_event_t *e);

// 初始化思维导图
void init_mindmap(void) {
    // 创建容器
    mindmap_container = lv_obj_create(thinking_screen);
    lv_obj_set_size(mindmap_container, lv_obj_get_width(thinking_screen), lv_obj_get_height(thinking_screen));
    lv_obj_set_pos(mindmap_container, 0, 0);
    
    // 创建根节点
    int center_x = lv_obj_get_width(thinking_screen) / 2;
    int center_y = (lv_obj_get_height(thinking_screen)) / 2;
    root_node = create_node(mindmap_container, center_x, center_y, "根节点", 0, NULL);
}

void thinking_screen_init(void){
    thinking_screen = lv_obj_create(NULL);
    
    // thinking 界面标题
    lv_obj_t *title = lv_label_create(thinking_screen);
    lv_label_set_text(title, " ");
    lv_obj_set_style_text_font(title, &chinese_font_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);
    
    // 初始化思维导图
    init_mindmap();
	
	  //thinking_pinyin_ime = lv_ime_pinyin_create(thinking_screen);
	  //lv_obj_set_style_text_font(thinking_pinyin_ime, &chinese_font_24, 0);
    
    // 返回按钮（缩小）
    lv_obj_t *back_btn = lv_btn_create(thinking_screen);
    lv_obj_set_size(back_btn, 80, 40);
    lv_obj_align(back_btn, LV_ALIGN_TOP_RIGHT, -10, 5);
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese_font_24, 0);
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_to_main_cb, LV_EVENT_CLICKED, NULL);

    // 界面扩大按钮
    lv_obj_t *zoom_in_btn = lv_btn_create(thinking_screen);
    lv_obj_set_size(zoom_in_btn, 120, 40);
    lv_obj_align(zoom_in_btn, LV_ALIGN_TOP_LEFT, 10, 5);
    lv_obj_t *zoom_in_label = lv_label_create(zoom_in_btn);
    lv_label_set_text(zoom_in_label, "+");
    lv_obj_set_style_text_font(zoom_in_label, &chinese_font_24, 0);
    lv_obj_center(zoom_in_label);
    lv_obj_add_event_cb(zoom_in_btn, zoom_in_cb, LV_EVENT_CLICKED, mindmap_container);

    // 界面缩小按钮
    lv_obj_t *zoom_out_btn = lv_btn_create(thinking_screen);
    lv_obj_set_size(zoom_out_btn, 120, 40);
    lv_obj_align(zoom_out_btn, LV_ALIGN_TOP_LEFT, 140, 5);
    lv_obj_t *zoom_out_label = lv_label_create(zoom_out_btn);
    lv_label_set_text(zoom_out_label, "-");
    lv_obj_set_style_text_font(zoom_out_label, &chinese_font_24, 0);
    lv_obj_center(zoom_out_label);
    lv_obj_add_event_cb(zoom_out_btn, zoom_out_cb, LV_EVENT_CLICKED, mindmap_container);

    // 清空按钮
    lv_obj_t *clear_btn = lv_btn_create(thinking_screen);
    lv_obj_set_size(clear_btn, 120, 40);
    lv_obj_align(clear_btn, LV_ALIGN_TOP_LEFT, 270, 5);
    lv_obj_t *clear_label = lv_label_create(clear_btn);
    lv_label_set_text(clear_label, "清空");
    lv_obj_set_style_text_font(clear_label, &chinese_font_24, 0);
    lv_obj_center(clear_label);
    lv_obj_add_event_cb(clear_btn, clear_mindmap_cb, LV_EVENT_CLICKED, NULL);

    // 插入图片按钮
    lv_obj_t *insert_btn = lv_btn_create(thinking_screen);
    lv_obj_set_size(insert_btn, 120, 40);
    lv_obj_align(insert_btn, LV_ALIGN_TOP_LEFT, 400, 5);
    lv_obj_t *insert_label = lv_label_create(insert_btn);
    lv_label_set_text(insert_label, "插入");
    lv_obj_set_style_text_font(insert_label, &chinese_font_24, 0);
    lv_obj_center(insert_label);
    lv_obj_add_event_cb(insert_btn, insert_image_cb, LV_EVENT_CLICKED, NULL);

    // 保存按钮
    lv_obj_t *save_btn = lv_btn_create(thinking_screen);
    lv_obj_set_size(save_btn, 120, 40);
    lv_obj_align(save_btn, LV_ALIGN_TOP_LEFT, 530, 5);
    lv_obj_t *save_label = lv_label_create(save_btn);
    lv_label_set_text(save_label, "保存");
    lv_obj_set_style_text_font(save_label, &chinese_font_24, 0);
    lv_obj_center(save_label);
    lv_obj_add_event_cb(save_btn, save_project_cb, LV_EVENT_CLICKED, NULL);

    // 打开按钮
    lv_obj_t *open_btn = lv_btn_create(thinking_screen);
    lv_obj_set_size(open_btn, 120, 40);
    lv_obj_align(open_btn, LV_ALIGN_TOP_LEFT, 660, 5);
    lv_obj_t *open_label = lv_label_create(open_btn);
    lv_label_set_text(open_label, "打开");
    lv_obj_set_style_text_font(open_label, &chinese_font_24, 0);
    lv_obj_center(open_label);
    lv_obj_add_event_cb(open_btn, open_project_cb, LV_EVENT_CLICKED, NULL);

    // 导出按钮
    lv_obj_t *export_btn = lv_btn_create(thinking_screen);
    lv_obj_set_size(export_btn, 120, 40);
    lv_obj_align(export_btn, LV_ALIGN_TOP_LEFT, 790, 5);
    lv_obj_t *export_label = lv_label_create(export_btn);
    lv_label_set_text(export_label, "导出");
    lv_obj_set_style_text_font(export_label, &chinese_font_24, 0);
    lv_obj_center(export_label);
    lv_obj_add_event_cb(export_btn, export_canvas_cb, LV_EVENT_CLICKED, NULL);

/*    
    // 重新绑定键盘回调
    lv_obj_remove_event_cb(global_keyboard, keyboard_ok_cb);
    lv_obj_add_event_cb(global_keyboard, mindmap_keyboard_ok_cb, LV_EVENT_CLICKED, NULL);
*/
}

// 初始化结构框图
void structure_screen_init(void) {
    structure_screen = lv_obj_create(NULL);
    
    // 先创建结构框图组件库（这会初始化 structure_content）
    create_structure_diagram(structure_screen);
	
	  //structure_pinyin_ime = lv_ime_pinyin_create(structure_screen);
	  //lv_obj_set_style_text_font(structure_pinyin_ime, &chinese_font_24, 0);
}

void show_main_buttons(void *anim_var, int32_t value) {
    
    LV_FONT_DECLARE(lv_font_montserrat_16);
	  lv_obj_t *scr = main_screen;
    if(anim_var != NULL) {
        lv_anim_t *a = (lv_anim_t *)anim_var;
        if(a->var != NULL) {
            scr = (lv_obj_t *)a->var;
        }
    }
    
    // 软件标题
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "嵌入式思维导图与结构框图软件");
    lv_obj_set_style_text_font(title, &chinese_font_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 50);

    // 思维导图 按钮
    lv_obj_t *thinking_btn = lv_btn_create(scr);
    lv_obj_set_size(thinking_btn, 200, 60);
    lv_obj_align(thinking_btn, LV_ALIGN_CENTER, -300, -50);
    lv_obj_t *thinking_label = lv_label_create(thinking_btn);
    lv_label_set_text(thinking_label, "思维导图");
    lv_obj_set_style_text_font(thinking_label, &chinese_font_24, 0);
    lv_obj_center(thinking_label);
    lv_obj_add_event_cb(thinking_btn, switch_to_thinking_cb, LV_EVENT_CLICKED, NULL);

    // 结构框图 按钮
    lv_obj_t *structure_btn = lv_btn_create(scr);
    lv_obj_set_size(structure_btn, 200, 60);
    lv_obj_align(structure_btn, LV_ALIGN_CENTER, 300, -50);
    lv_obj_t *structure_label = lv_label_create(structure_btn);
    lv_label_set_text(structure_label, "结构框图");
    lv_obj_set_style_text_font(structure_label, &chinese_font_24, 0);
    lv_obj_center(structure_label);
    lv_obj_add_event_cb(structure_btn, switch_to_structure_cb, LV_EVENT_CLICKED, NULL);
}

void set_main_screen(){
	  //设置主屏幕
	  main_screen = lv_obj_create(NULL);
	  lv_scr_load(main_screen);

	  //设置全局键盘（只创建一次）
    /*if(global_keyboard == NULL) {
        global_keyboard = lv_keyboard_create(main_screen);
        lv_obj_add_event_cb(global_keyboard, keyboard_ok_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_add_flag(global_keyboard, LV_OBJ_FLAG_HIDDEN);
    }*/
		
	  //动画轴
	  lv_anim_timeline_t* timeline = lv_anim_timeline_create();
	  
	  //设置 logo 图像源
	  logo = lv_img_create(main_screen);

	  logo_buffer = sdram_malloc(200 * 200 * 3 + 4); //free !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	  read_file_to_array("0:/Logo.bin", logo_buffer, 200 * 200 * 3 + 4);
	  creater_img_struct(logo_buffer, &logo_struct, 200, 200);
	  lv_img_set_src(logo, &logo_struct);
	
	  //居中放置 logo 
	  lv_obj_center(logo);

	  // logo 动画
    lv_anim_t fade_in_logo, rotate, zoom_in;
    lv_anim_init(&fade_in_logo);
    lv_anim_set_var(&fade_in_logo, logo);
    lv_anim_set_exec_cb(&fade_in_logo, (lv_anim_exec_xcb_t)fade_in_cb);
    lv_anim_set_values(&fade_in_logo, LV_OPA_0, LV_OPA_COVER);
    lv_anim_set_time(&fade_in_logo, 3000);
		lv_anim_timeline_add(timeline, 0, &fade_in_logo);
		
		lv_anim_init(&rotate);
    lv_anim_set_var(&rotate, logo);
    lv_anim_set_exec_cb(&rotate, (lv_anim_exec_xcb_t)rotate_cb);
    lv_anim_set_values(&rotate, 0, 3600);
    lv_anim_set_time(&rotate, 3000);
		lv_anim_set_path_cb(&rotate, lv_anim_path_bounce);
		lv_anim_timeline_add(timeline, 0, &rotate);
		
		lv_anim_init(&zoom_in);
    lv_anim_set_var(&zoom_in, logo);
    lv_anim_set_exec_cb(&zoom_in, (lv_anim_exec_xcb_t)logo_zoom_in_cb);
    lv_anim_set_values(&zoom_in, 0, 256);
    lv_anim_set_time(&zoom_in, 3000);
		lv_anim_set_path_cb(&zoom_in, lv_anim_path_bounce);
		lv_anim_timeline_add(timeline, 0, &zoom_in);
	
		//开发者说明标签
	  LV_FONT_DECLARE(chinese_font_24);
    LV_FONT_DECLARE(lv_font_montserrat_16);
	  developer_notes_btn = lv_btn_create(main_screen);
	  lv_obj_t *developer_notes_label = lv_label_create(developer_notes_btn);
	  lv_obj_set_size(developer_notes_btn, 150, 50);
	  lv_obj_align(developer_notes_btn, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
  	lv_obj_center(developer_notes_label);
	  lv_label_set_text(developer_notes_label, "开发者说明");
	  lv_obj_set_style_text_font(developer_notes_label, &chinese_font_24, 0);
	
	//开发者说明动画
	  lv_anim_t fade_in_note;
	  lv_anim_init(&fade_in_note);
    lv_anim_set_var(&fade_in_note, developer_notes_btn);
    lv_anim_set_exec_cb(&fade_in_note, (lv_anim_exec_xcb_t)fade_in_cb);
    lv_anim_set_values(&fade_in_note, LV_OPA_0, LV_OPA_COVER);
    lv_anim_set_time(&fade_in_note, 3000);
	  lv_anim_timeline_add(timeline, 3000, &fade_in_note);
    
    // 添加开发者说明按钮点击事件
    lv_obj_add_event_cb(developer_notes_btn, developer_notes_cb, LV_EVENT_CLICKED, NULL);
    
    //播放动画
    lv_anim_timeline_start(timeline);

/*
		lv_obj_t * pinyin_ime = lv_ime_pinyin_create(main_screen);
		lv_obj_t * ta = lv_textarea_create(main_screen);
		lv_obj_set_style_text_font(pinyin_ime, &chinese_font_24, 0);
		lv_obj_set_style_text_font(ta, &chinese_font_24, 0);
     
    global_keyboard = lv_keyboard_create(main_screen);
    lv_obj_set_size(global_keyboard, 1024, 250);
    lv_obj_align(global_keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    // 注释掉默认隐藏（让键盘默认显示）
    lv_obj_add_flag(global_keyboard, LV_OBJ_FLAG_HIDDEN); 
    result_label = lv_label_create(main_screen);

    // 4. 关联输入法-键盘-文本框
    lv_ime_pinyin_set_keyboard(global_pinyin_ime, global_keyboard);
    lv_keyboard_set_textarea(global_keyboard, ta); // 键盘绑定文本框

    // 5. 修复回调函数
    lv_obj_add_event_cb(global_keyboard, keyboard_ok_cb, LV_EVENT_CLICKED, global_keyboard);
    
    // 6. 文本框自动聚焦
    lv_obj_add_state(ta, LV_STATE_FOCUSED);
    lv_obj_add_event_cb(global_keyboard, keyboard_ok_cb, LV_EVENT_CLICKED, NULL);
		
    // 动画结束回调
    lv_anim_t end_anim;
    lv_anim_init(&end_anim);
    lv_anim_set_var(&end_anim, main_screen);
    lv_anim_set_exec_cb(&end_anim, show_main_buttons);
    lv_anim_set_values(&end_anim, 0, 1);
    lv_anim_set_time(&end_anim, 0);
    lv_anim_timeline_add(timeline, 2000, &end_anim);
*/

    
    // 播放动画
    //lv_anim_timeline_start(timeline);
/*    
    // 创建一个临时文本框用于初始化
		lv_obj_t *ta = lv_textarea_create(main_screen);
		lv_obj_set_style_text_font(ta, &chinese_font_24, 0);
		
		// 初始化全局中文输入法
		global_pinyin_ime = lv_ime_pinyin_create(main_screen);
		
			lv_obj_set_style_text_font(global_pinyin_ime, &chinese_font_24, 0);
			// 确保输入法可见
			lv_obj_clear_flag(global_pinyin_ime, LV_OBJ_FLAG_HIDDEN);
			// 调整输入法位置
			lv_obj_align(global_pinyin_ime, LV_ALIGN_BOTTOM_MID, 0, -260);
		
		
		// 初始化全局键盘
		global_keyboard = lv_keyboard_create(main_screen);
		lv_obj_set_size(global_keyboard, 1024, 250);
		lv_obj_align(global_keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
		// 默认隐藏键盘
		lv_obj_add_flag(global_keyboard, LV_OBJ_FLAG_HIDDEN); 

		// 关联输入法-键盘-文本框
		if (global_pinyin_ime && global_keyboard) {
			lv_ime_pinyin_set_keyboard(global_pinyin_ime, global_keyboard);
			lv_keyboard_set_textarea(global_keyboard, ta); // 键盘绑定文本框
		}

		// 添加键盘回调
		lv_obj_add_event_cb(global_keyboard, keyboard_ok_cb, LV_EVENT_CLICKED, NULL);
		
		// 文本框自动聚焦
		lv_obj_add_state(ta, LV_STATE_FOCUSED);
*/

		// 点击屏幕跳过动画
		lv_obj_add_event_cb(main_screen, skip_anim_cb, LV_EVENT_CLICKED, timeline);
		show_main_buttons(NULL,0);
}

void creater_img_struct(uint8_t *img_buffer, lv_img_dsc_t *img_struct, uint16_t width, uint16_t height){
	  img_struct->header.always_zero = 0;
		img_struct->header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
		img_struct->header.w = width;
		img_struct->header.h = height;
		img_struct->header.reserved = 0;
		img_struct->data_size = (uint32_t)width * (uint32_t)height * 3;
		img_struct->data = img_buffer + 4;
}
