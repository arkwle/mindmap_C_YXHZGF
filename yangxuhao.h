#ifndef __YANGXUHAO_H
#define __YANGXUHAO_H

#include "drivers.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"
#include "lvgl.h"

extern lv_obj_t *mindmap_canvas;   
extern lv_obj_t *block_canvas;     

void mindmap_screen_init(lv_event_t *e);    
void block_diagram_screen_init(lv_event_t *e);
void return_to_main_cb(lv_event_t *e); 

// 通用键盘收起函数声明
void keyboard_hide(void);
// 通用键盘OK回调声明
void keyboard_ok_cb(lv_event_t *e);

#endif

