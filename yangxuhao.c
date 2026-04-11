#include "lvgl.h" 
#include "yangxuhao.h"
#include "zhaguifan.h"  

#ifndef LV_EVENT_DRAG_END
#define LV_EVENT_DRAG_END 13
#endif

static uint32_t last_click_time = 0;    
static lv_obj_t *last_click_obj = NULL;
#define DOUBLE_CLICK_THRESHOLD 400      

LV_FONT_DECLARE(chinese_font_24);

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

static void text_edit_finish_cb(lv_event_t *e) {
    lv_obj_t *ta = lv_event_get_target(e);
    lv_obj_t *label = (lv_obj_t *)lv_event_get_user_data(e);
    
    lv_label_set_text(label, lv_textarea_get_text(ta));
    lv_obj_clear_flag(label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_del(ta);
    lv_obj_add_flag(global_keyboard, LV_OBJ_FLAG_HIDDEN);
}

void start_text_edit(lv_obj_t *target, lv_obj_t *label) {
    lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *ta = lv_textarea_create(target);
    lv_textarea_set_text(ta, lv_label_get_text(label));
    lv_obj_set_size(ta, lv_obj_get_width(target), lv_obj_get_height(target));
    lv_obj_center(ta);
    lv_obj_set_style_text_font(ta, &chinese_font_24, 0);

    lv_keyboard_set_textarea(global_keyboard, ta);
    lv_obj_clear_flag(global_keyboard, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(ta, text_edit_finish_cb, LV_EVENT_DEFOCUSED, label);
}

typedef struct mindmap_node {
    char text[64];
    lv_obj_t *container;
    lv_obj_t *label;
    lv_obj_t *line;
    struct mindmap_node *parent;
    struct mindmap_node **children;
    uint8_t child_cnt;
} mindmap_node_t;

static mindmap_node_t *root_node = NULL;
static lv_obj_t *mindmap_canvas = NULL;

static void mindmap_back_cb(lv_event_t *e) {
    lv_scr_load(main_screen);
}

static void mindmap_node_event_cb(lv_event_t *e) {
    mindmap_node_t *node = (mindmap_node_t *)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED) {
        // ====================== ??:v8 ?????? ======================
        uint32_t now = lv_tick_get();
        if(last_click_obj == node->container && (now - last_click_time) < DOUBLE_CLICK_THRESHOLD) {
            // ??:??????
            start_text_edit(node->container, node->label);
            // ??????
            last_click_time = 0;
            last_click_obj = NULL;
            return; 
        }
        // ======================================================================

        char text[32];
        snprintf(text, sizeof(text), "??%d", node->child_cnt + 1);
        
        mindmap_node_t *child = lv_mem_alloc(sizeof(mindmap_node_t));
        memset(child, 0, sizeof(mindmap_node_t));
        strncpy(child->text, text, sizeof(child->text)-1);
        child->parent = node;
        child->container = lv_obj_create(mindmap_canvas);
        lv_obj_set_size(child->container, 100, 40);
        lv_obj_set_style_bg_opa(child->container, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(child->container, 0, 0);
        child->label = lv_label_create(child->container);
        lv_label_set_text(child->label, child->text);
        lv_obj_set_style_text_font(child->label, &chinese_font_24, 0);
        lv_obj_center(child->label);
        lv_obj_add_event_cb(child->container, mindmap_node_event_cb, LV_EVENT_ALL, child);
        node->children = lv_mem_realloc(node->children, sizeof(mindmap_node_t*) * (node->child_cnt + 1));
        node->children[node->child_cnt++] = child;
        lv_obj_set_pos(child->container, 
            lv_obj_get_x(node->container) + 150,
            lv_obj_get_y(node->container) + node->child_cnt * 60 - 30);
        child->line = lv_line_create(mindmap_canvas);
        lv_point_t points[2] = {
            {lv_obj_get_x(node->container) + lv_obj_get_width(node->container), 
             lv_obj_get_y(node->container) + lv_obj_get_height(node->container)/2},
            {lv_obj_get_x(child->container), 
             lv_obj_get_y(child->container) + lv_obj_get_height(child->container)/2}
        };
        lv_line_set_points(child->line, points, 2);
        lv_obj_set_style_line_width(child->line, 2, 0);

        // ====================== ??:??????(????????) ======================
        last_click_time = now;
        last_click_obj = node->container;
    }
    // ????? else if(code == LV_EVENT_DOUBLE_CLICKED) ??
    else if(code == LV_EVENT_LONG_PRESSED) {
        lv_obj_set_drag(node->container, true);
    }
}
void mindmap_screen_init(lv_event_t *e) {

    lv_obj_t *mindmap_screen = lv_obj_create(NULL);
    lv_scr_load(mindmap_screen);
    lv_obj_set_style_bg_color(mindmap_screen, lv_color_white(), 0);

    lv_obj_t *toolbar = lv_obj_create(mindmap_screen);
    lv_obj_set_size(toolbar, 1024, 50);
    lv_obj_align(toolbar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_radius(toolbar, 0, 0);

    lv_obj_t *back_btn = lv_btn_create(toolbar);
    lv_obj_set_size(back_btn, 80, 40);
    lv_obj_align(back_btn, LV_ALIGN_LEFT_MID, 10, 0);
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "??");
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, mindmap_back_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *save_btn = lv_btn_create(toolbar);
    lv_obj_set_size(save_btn, 80, 40);
    lv_obj_align(save_btn, LV_ALIGN_LEFT_MID, 100, 0);
    lv_obj_t *save_label = lv_label_create(save_btn);
    lv_label_set_text(save_label, "??");
    lv_obj_center(save_label);

    lv_obj_t *export_btn = lv_btn_create(toolbar);
    lv_obj_set_size(export_btn, 80, 40);
    lv_obj_align(export_btn, LV_ALIGN_LEFT_MID, 190, 0);
    lv_obj_t *export_label = lv_label_create(export_btn);
    lv_label_set_text(export_label, "??BMP");
    lv_obj_center(export_label);

    lv_obj_t *clear_btn = lv_btn_create(toolbar);
    lv_obj_set_size(clear_btn, 80, 40);
    lv_obj_align(clear_btn, LV_ALIGN_LEFT_MID, 280, 0);
    lv_obj_t *clear_label = lv_label_create(clear_btn);
    lv_label_set_text(clear_label, "??");
    lv_obj_center(clear_label);

    mindmap_canvas = lv_obj_create(mindmap_screen);
    lv_obj_set_size(mindmap_canvas, 1024, 550);
    lv_obj_align(mindmap_canvas, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_opa(mindmap_canvas, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(mindmap_canvas, 0, 0);

    root_node = lv_mem_alloc(sizeof(mindmap_node_t));
    memset(root_node, 0, sizeof(mindmap_node_t));
    strncpy(root_node->text, "???", sizeof(root_node->text)-1);

    root_node->container = lv_obj_create(mindmap_canvas);
    lv_obj_set_size(root_node->container, 100, 40);
    lv_obj_set_style_bg_opa(root_node->container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(root_node->container, 0, 0);

    root_node->label = lv_label_create(root_node->container);
    lv_label_set_text(root_node->label, root_node->text);
    lv_obj_set_style_text_font(root_node->label, &chinese_font_24, 0);
    lv_obj_center(root_node->label);

    lv_obj_add_event_cb(root_node->container, mindmap_node_event_cb, LV_EVENT_ALL, root_node);
    lv_obj_set_pos(root_node->container, 100, 275);
}

int *p=NULL;
typedef enum {
    COMP_RECT,      
    COMP_ROUND_RECT, 
    COMP_DIAMOND,  
    COMP_PARALLEL,  
    COMP_TRAPEZOID, 
    COMP_CIRCLE,     
    COMP_ARROW,    
    COMP_TEXT     
} comp_type_t;

static lv_obj_t *block_canvas = NULL;
static bool is_connecting = false;
static lv_obj_t *start_comp = NULL;

static void block_back_cb(lv_event_t *e) {
    lv_scr_load(main_screen);
}

static void connect_btn_cb(lv_event_t *e) {
    is_connecting = !is_connecting;
    if(is_connecting) {
        lv_obj_add_state(lv_event_get_target(e), LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(lv_event_get_target(e), LV_STATE_CHECKED);
        start_comp = NULL;
    }
}

static void block_comp_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *comp = lv_event_get_target(e);
    lv_obj_t *label = lv_obj_get_child(comp, 0);

    if(is_connecting && code == LV_EVENT_CLICKED) {
        if(start_comp == NULL) {
            start_comp = comp;
            lv_obj_add_state(start_comp, LV_STATE_FOCUSED);
        } else {
            lv_obj_t *line = lv_line_create(block_canvas);
            lv_point_t points[2] = {
                {lv_obj_get_x(start_comp) + lv_obj_get_width(start_comp)/2, 
                 lv_obj_get_y(start_comp) + lv_obj_get_height(start_comp)/2},
                {lv_obj_get_x(comp) + lv_obj_get_width(comp)/2, 
                 lv_obj_get_y(comp) + lv_obj_get_height(comp)/2}
            };
            lv_line_set_points(line, points, 2);
            lv_obj_set_style_line_width(line, 2, 0);

            lv_obj_clear_state(start_comp, LV_STATE_FOCUSED);
            start_comp = NULL;
        }
        return;
    }

    if(code == LV_EVENT_CLICKED) {
        uint32_t now = lv_tick_get();
        if(last_click_obj == comp && (now - last_click_time) < DOUBLE_CLICK_THRESHOLD) {
            start_text_edit(comp, label);
            last_click_time = 0;
            last_click_obj = NULL;
            return;
        }
        last_click_time = now;
        last_click_obj = comp;
    }
		
    else if(code == LV_EVENT_LONG_PRESSED) {
        lv_obj_set_drag(comp, true);
    }
}

static void comp_drag_end_cb(lv_event_t *e) {
    if(lv_event_get_code(e) == LV_EVENT_DRAG_END) {
        lv_obj_t *btn = lv_event_get_target(e);
        comp_type_t type = *(comp_type_t *)lv_event_get_user_data(e);
        
        lv_point_t pos;
        lv_indev_get_point(lv_indev_get_act(), &pos);
        
        lv_obj_t *comp = lv_obj_create(block_canvas);
        lv_obj_set_size(comp, 120, 80);
        lv_obj_set_pos(comp, pos.x - 60, pos.y - 40);

        switch(type) {
            case COMP_RECT:
                lv_obj_set_style_radius(comp, 0, 0);
                break;
            case COMP_ROUND_RECT:
                lv_obj_set_style_radius(comp, 10, 0);
                break;
            case COMP_DIAMOND:
                lv_obj_set_style_transform_angle(comp, 45, 0);
                break;
            case COMP_PARALLEL:
                lv_obj_set_style_transform_angle(comp, 150, 0);
                break;
            case COMP_CIRCLE:
                lv_obj_set_style_radius(comp, LV_RADIUS_CIRCLE, 0);
                break;
            case COMP_TEXT:
                lv_obj_set_style_bg_opa(comp, LV_OPA_TRANSP, 0);
                lv_obj_set_style_border_width(comp, 0, 0);
                break;
            default:
                break;
        }

        lv_obj_t *label = lv_label_create(comp);
        lv_label_set_text(label, "??");
        lv_obj_set_style_text_font(label, &chinese_font_24, 0);
        lv_obj_center(label);

        lv_obj_add_event_cb(comp, block_comp_event_cb, LV_EVENT_ALL, NULL);
        
        lv_obj_set_pos(btn, 10, 10 + (int)type*65);
    }
}



void block_diagram_screen_init(lv_event_t *e) {
    // ????????
    lv_obj_t *block_screen = lv_obj_create(NULL);
    lv_scr_load(block_screen);
    lv_obj_set_style_bg_color(block_screen, lv_color_white(), 0);

    // ?????
    lv_obj_t *toolbar = lv_obj_create(block_screen);
    lv_obj_set_size(toolbar, 1024, 50);
    lv_obj_align(toolbar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_radius(toolbar, 0, 0);

    // ????
    lv_obj_t *back_btn = lv_btn_create(toolbar);
    lv_obj_set_size(back_btn, 80, 40);
    lv_obj_align(back_btn, LV_ALIGN_LEFT_MID, 10, 0);
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "??");
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, block_back_cb, LV_EVENT_CLICKED, NULL);

    // ????
    lv_obj_t *connect_btn = lv_btn_create(toolbar);
    lv_obj_set_size(connect_btn, 80, 40);
    lv_obj_align(connect_btn, LV_ALIGN_LEFT_MID, 100, 0);
    lv_obj_t *connect_label = lv_label_create(connect_btn);
    lv_label_set_text(connect_label, "??");
    lv_obj_center(connect_label);
    lv_obj_add_event_cb(connect_btn, connect_btn_cb, LV_EVENT_CLICKED, NULL);

    // ??????
    lv_obj_t *img_btn = lv_btn_create(toolbar);
    lv_obj_set_size(img_btn, 100, 40);
    lv_obj_align(img_btn, LV_ALIGN_LEFT_MID, 190, 0);
    lv_obj_t *img_label = lv_label_create(img_btn);
    lv_label_set_text(img_label, "????");
    lv_obj_center(img_label);

    // ??????????
    lv_obj_t *save_btn = lv_btn_create(toolbar);
    lv_obj_set_size(save_btn, 80, 40);
    lv_obj_align(save_btn, LV_ALIGN_LEFT_MID, 300, 0);
    lv_obj_t *save_label = lv_label_create(save_btn);
    lv_label_set_text(save_label, "??");
    lv_obj_center(save_label);

    lv_obj_t *export_btn = lv_btn_create(toolbar);
    lv_obj_set_size(export_btn, 80, 40);
    lv_obj_align(export_btn, LV_ALIGN_LEFT_MID, 390, 0);
    lv_obj_t *export_label = lv_label_create(export_btn);
    lv_label_set_text(export_label, "??BMP");
    lv_obj_center(export_label);

    lv_obj_t *clear_btn = lv_btn_create(toolbar);
    lv_obj_set_size(clear_btn, 80, 40);
    lv_obj_align(clear_btn, LV_ALIGN_LEFT_MID, 480, 0);
    lv_obj_t *clear_label = lv_label_create(clear_btn);
    lv_label_set_text(clear_label, "??");
    lv_obj_center(clear_label);

    // ?????
    lv_obj_t *comp_bar = lv_obj_create(block_screen);
    lv_obj_set_size(comp_bar, 150, 550);
    lv_obj_align(comp_bar, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_radius(comp_bar, 0, 0);

    // 8?????
    const char *comp_names[] = {"??", "????", "??", "?????", 
                               "??", "??", "??", "??"};
    static comp_type_t comp_types[] = {COMP_RECT, COMP_ROUND_RECT, COMP_DIAMOND, COMP_PARALLEL,
                               COMP_TRAPEZOID, COMP_CIRCLE, COMP_ARROW, COMP_TEXT};

    for(int i=0; i<8; i++) {
        lv_obj_t *btn = lv_btn_create(comp_bar);
        lv_obj_set_size(btn, 130, 50);
        lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 10 + i*65);
        lv_obj_t *label = lv_label_create(btn);
        lv_label_set_text(label, comp_names[i]);
        lv_obj_set_style_text_font(label, &chinese_font_24, 0);
        lv_obj_center(label);

        // ??????
        lv_obj_set_drag(btn, true);
        lv_obj_add_event_cb(btn, comp_drag_end_cb, LV_EVENT_DRAG_END, &comp_types[i]);
    }

    block_canvas = lv_obj_create(block_screen);
    lv_obj_set_size(block_canvas, 874, 550);
    lv_obj_align(block_canvas, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_bg_opa(block_canvas, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(block_canvas, 0, 0);
}



