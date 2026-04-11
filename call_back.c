#include "mindset.h"
#include "lvgl.h"

extern Node *root_node;
extern lv_obj_t *mindmap_container;
extern lv_obj_t *editing_textarea;
extern Node *editing_node;

extern lv_obj_t *main_screen;
extern lv_obj_t *thinking_screen;
extern lv_obj_t *structure_screen;
extern lv_obj_t *logo;
extern uint8_t *logo_buffer;
extern lv_img_dsc_t logo_struct;

// 全局中文输入法
extern lv_obj_t *global_pinyin_ime;
extern lv_obj_t *global_keyboard;

void back_to_main_cb(lv_event_t *e)
{
    lv_scr_load(main_screen);
}

void switch_to_thinking_cb(lv_event_t *e)
{
    if(thinking_screen == NULL)
    {
        thinking_screen_init();
    }
    lv_scr_load(thinking_screen);
}

void switch_to_structure_cb(lv_event_t *e)
{
    if(structure_screen == NULL)
    {
        structure_screen_init();
    }
    lv_scr_load(structure_screen);
}

void keyboard_ok_cb(lv_event_t *e)
{
    lv_obj_t *kb = lv_event_get_target(e);
	  uint16_t btn_id = lv_btnmatrix_get_selected_btn(kb);
    const char *btn_text = lv_keyboard_get_btn_text(kb, btn_id);

   if(strcmp(btn_text, LV_SYMBOL_OK) == 0)
   {
          lv_obj_t *ta = lv_keyboard_get_textarea(kb);
          const char *input_text = lv_textarea_get_text(ta);
          lv_textarea_set_text(ta, "");
          lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    }

}

// 跳过动画回调
void skip_anim_cb(lv_event_t *e) {
	  static char only_once = 1;
	  if(only_once){
			  lv_anim_timeline_t *timeline = (lv_anim_timeline_t *)lv_event_get_user_data(e);
        lv_anim_timeline_set_progress(timeline, 32767);
	      lv_anim_timeline_del(timeline);
			  only_once = 0;
		}
}

void fade_in_cb(void *anim, uint8_t opa) {
		lv_obj_set_style_opa(anim, opa, 0);
}

void rotate_cb(void *anim, uint16_t angle) {
		lv_img_set_angle(anim, angle);
}

void zoom_in_cb(void *anim, uint16_t scale){
	  lv_img_set_zoom(anim, scale);
}
