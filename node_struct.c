#include "mindset.h"
#include "lvgl.h"

extern lv_obj_t *main_screen;
extern lv_obj_t *thinking_screen;
extern lv_obj_t *structure_screen;
extern lv_obj_t *logo;
extern uint8_t *logo_buffer;
extern lv_img_dsc_t logo_struct;

// 全局中文输入法
extern lv_obj_t *global_pinyin_ime;
extern lv_obj_t *global_keyboard;

Node *root_node = NULL;
lv_obj_t *mindmap_container = NULL;
lv_obj_t *editing_textarea = NULL;
Node *editing_node = NULL;

// 节点点击回调
void node_click_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;
    
    // 计算子节点位置
    int child_x = node->x + HORIZONTAL_SPACING;
    int child_y = node->y - (node->child_count * VERTICAL_SPACING / 2) + (node->child_count * VERTICAL_SPACING);
    
    // 创建子节点
    char text[20];
    sprintf(text, "子节点%d", node->child_count + 1);
    Node *child = create_node(mindmap_container, child_x, child_y, text, node->level + 1, node);
    
    if (child) {
        node->children[node->child_count++] = child;
        
        // 绘制连线
        draw_connection(mindmap_container, node->x, node->y, child->x, child->y);
    }
}

// 节点双击回调（使用长按模拟）
void node_double_click_cb(lv_event_t *e) {
    Node *node = (Node *)lv_event_get_user_data(e);
    if (!node) return;
    
    // 保存当前编辑节点
    editing_node = node;
    
    // 创建文本框
    if (!editing_textarea) {
        editing_textarea = lv_textarea_create(thinking_screen);
        lv_obj_set_size(editing_textarea, NODE_WIDTH, NODE_HEIGHT);
        lv_obj_set_style_text_font(editing_textarea, &chinese_font_24, 0);
    }
    
    // 设置文本框位置和内容
    lv_obj_set_pos(editing_textarea, node->x - NODE_WIDTH/2, node->y - NODE_HEIGHT/2);
    lv_textarea_set_text(editing_textarea, lv_label_get_text(node->label));
    
    // 显示键盘
    lv_keyboard_set_textarea(global_keyboard, editing_textarea);
    lv_obj_clear_flag(global_keyboard, LV_OBJ_FLAG_HIDDEN);

    // 聚焦文本框
    lv_obj_add_state(editing_textarea, LV_STATE_FOCUSED);
}


// 绘制连线
void draw_connection(lv_obj_t *parent, int x1, int y1, int x2, int y2) {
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
    // 将连线移到最底层，这样节点会显示在连线上方
    lv_obj_move_to_index(line, 0);
}

// 创建节点
Node *create_node(lv_obj_t *parent, int x, int y, const char *text, int level, Node *parent_node) {
    Node *node = (Node *)sdram_malloc(sizeof(Node));
    if (!node) return NULL;
    
    // 初始化节点
    node->parent = parent_node;
    node->level = level;
    node->child_count = 0;
    for (int i = 0; i < 10; i++) {
        node->children[i] = NULL;
    }
    
    // 创建节点容器
    node->node = lv_obj_create(parent);
    lv_obj_set_size(node->node, NODE_WIDTH, NODE_HEIGHT);
    lv_obj_set_pos(node->node, x - NODE_WIDTH/2, y - NODE_HEIGHT/2);
    lv_obj_set_style_radius(node->node, 10, 0);
    lv_obj_set_style_bg_color(node->node, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(node->node, 2, 0);
    lv_obj_set_style_border_color(node->node, lv_color_hex(0x000000), 0);
    
    // 创建标签
    node->label = lv_label_create(node->node);
    lv_label_set_text(node->label, text);
    lv_obj_set_style_text_font(node->label, &chinese_font_24, 0);
    lv_obj_center(node->label);
    
    // 保存位置
    node->x = x;
    node->y = y;
    
    // 添加点击事件
    lv_obj_add_event_cb(node->node, node_click_cb, LV_EVENT_CLICKED, node);
    
    // 添加双击事件
    lv_obj_add_event_cb(node->node, node_double_click_cb, LV_EVENT_LONG_PRESSED, node);
    
    return node;
}