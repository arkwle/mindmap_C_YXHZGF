#include "drivers.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"

// 自动布局参数
#define NODE_WIDTH 120
#define NODE_HEIGHT 60
#define HORIZONTAL_SPACING 150
#define VERTICAL_SPACING 100

LV_FONT_DECLARE(chinese_font_24);

/*****************************************************************************
                              Container node struct
*****************************************************************************/

typedef struct Node Node;

typedef struct Node {
    lv_obj_t *node;
    lv_obj_t *label;
    int x;
    int y;
    int level;
    struct Node *parent;
    struct Node *children[10];
    int child_count;
} Node;


/*****************************************************************************
                                  Funtions
*****************************************************************************/


//to erase warning
int read_file_to_array(const char* filename, uint8_t* buffer, uint32_t max_size);

//call_back
void fade_in_cb(void *anim, uint8_t opa);
void rotate_cb(void *anim, uint16_t angle);
void zoom_in_cb(void *anim, uint16_t scale);
void back_to_main_cb(lv_event_t *e);
void switch_to_thinking_cb(lv_event_t *e);
void switch_to_structure_cb(lv_event_t *e);
void keyboard_ok_cb(lv_event_t *e);
void skip_anim_cb(lv_event_t *e);

//initiation
void show_main_buttons(void *anim_var, int32_t value);
void set_main_screen();
void init_mindmap(void);
void thinking_screen_init(void);
void structure_screen_init(void);
void creater_img_struct(uint8_t * img_buffer, lv_img_dsc_t *img_struct, uint8_t width, uint8_t height);

//node_struct
Node *create_node(lv_obj_t *parent, int x, int y, const char *text, int level, Node *parent_node);
void draw_connection(lv_obj_t *parent, int x1, int y1, int x2, int y2);
void node_click_cb(lv_event_t *e);
void node_double_click_cb(lv_event_t *e);
	
