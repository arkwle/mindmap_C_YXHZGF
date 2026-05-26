#include "drivers.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"
#include <stdbool.h>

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
    int id;
	int child_count;
	int level;
    lv_obj_t *node;
	lv_obj_t *label;
    Node *father;
	lv_obj_t *father_label;
	lv_obj_t *father_line;
	lv_point_t points[2];
	Node *first_child, *last_child;
	Node *next_brother;
    int x;
    int y;
    int width;
    int height;
    float scale;
} Node;


/*****************************************************************************
                                  Funtions
*****************************************************************************/


//to erase warning
int read_file_to_array(const char* filename, uint8_t* buffer, uint32_t max_size);

//call_back
void fade_in_cb(void *anim, uint8_t opa);
void rotate_cb(void *anim, uint16_t angle);
void logo_zoom_in_cb(void *anim, uint16_t scale);
void back_to_main_cb(lv_event_t *e);
void switch_to_thinking_cb(lv_event_t *e);
void switch_to_structure_cb(lv_event_t *e);
void keyboard_ok_cb(lv_event_t *e);
void skip_anim_cb(lv_event_t *e);
void container_scroll_cb(lv_event_t *e);

//initiation
void show_main_buttons(void *anim_var, int32_t value);
void set_main_screen();
void init_mindmap(void);
void thinking_screen_init(void);
void structure_screen_init(void);
void creater_img_struct(uint8_t * img_buffer, lv_img_dsc_t *img_struct, uint16_t width, uint16_t height);

//node_struct
Node *create_node(lv_obj_t *parent, int x, int y, const char *text, int level, Node *parent_node);
void draw_connection(Node *fa, Node *ch);
void update_node_connections(Node *node);
void node_click_cb(lv_event_t *e);
void node_long_press_cb(lv_event_t *e);
void timer_click_event(lv_timer_t * timer);
void clear_mindmap(void);
void clear_mindmap_cb(lv_event_t *e);
void insert_image_cb(lv_event_t *e);
void delete_button_cb(lv_event_t *e);
void cancel_button_cb(lv_event_t *e);
uint16_t delta(uint16_t x, uint16_t y);
void node_drag_start_cb(lv_event_t *e);
void node_drag_end_cb(lv_event_t *e);
void node_drag_cb(lv_event_t *e);

// 结构框图组件类型枚举
typedef enum {
    COMPONENT_RECTANGLE,      // 直角矩形
    COMPONENT_ROUNDED_RECT,   // 圆角矩形
    COMPONENT_DIAMOND,        // 菱形
    COMPONENT_PARALLELOGRAM,  // 平行四边形
    COMPONENT_TRAPEZOID,       // 等腰梯形
    COMPONENT_CIRCLE,          // 圆形/椭圆
    COMPONENT_ARROW,           // 箭头标注组件
    COMPONENT_TEXT_BOX         // 透明文本标注框
} ComponentType;

// 结构框图组件结构体
typedef struct Component Component;

// 连线结构体
typedef struct Connection Connection;

typedef struct Component {
    int id;
    lv_obj_t *obj;
    lv_obj_t *label;
    ComponentType type;
	  Connection *head;
    int x;
    int y;
    int width;
    int height;
    float scale;
} Component;

// 全局变量声明
extern Component *editing_component;

typedef struct Connection {
    lv_obj_t *line;
    lv_obj_t *label;
	  Component *to;
	  lv_point_t points[2];
	  Connection *next, *inv, *last;
} Connection;

//structure diagram
extern lv_obj_t *structure_content;
extern lv_obj_t *developer_notes_btn;
void create_structure_diagram(lv_obj_t *parent);
void init_structure_components(lv_obj_t *parent);
Component *create_component(ComponentType type, int x, int y, const char *text);
void component_event_cb(lv_event_t *e);
void connect_btn_cb(lv_event_t *e);
void component_bar_btn_cb(lv_event_t *e);
void draw_connection_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void clear_connection_line();
void update_connections(Component *comp);
void delete_component(Component *comp);
void select_component(Component *comp);
void deselect_component(void);
void clear_canvas(void);
void clear_canvas_cb(lv_event_t *e);
void adjust_component_size(Component *comp);
void canvas_click_cb(lv_event_t *e);
void draw_shape_cb(lv_event_t *e);
void developer_notes_cb(lv_event_t *e);
void link_overview_cb(lv_event_t *e);
Component *find_touch_component(lv_point_t point);
void add_connection(Component *start, Component *end);
void comp_node_drag_start_cb(lv_event_t *e);
void comp_node_drag_end_cb(lv_event_t *e);
void comp_node_drag_cb(lv_event_t *e);

// 连线标签编辑
extern lv_obj_t *editing_line_label;
extern Node *editing_line_label_node;
extern Connection *editing_line_label_conn;

// 结构框图图片插入
void struct_insert_image_cb(lv_event_t *e);
