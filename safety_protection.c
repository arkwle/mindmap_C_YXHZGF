#include "safety_protection.h"
#include "lvgl.h"

// 全局防护状态
static SafetyProtection g_safety = {0};

// 获取系统时间戳（毫秒）
static uint32_t get_timestamp_ms(void) {
    return lv_tick_get();
}

// 初始化防护系统
void safety_init(void) {
    g_safety.last_operation_time = 0;
    g_safety.operations_this_second = 0;
    g_safety.last_second_timestamp = 0;
    g_safety.is_processing = 0;
    g_safety.operation_start_time = 0;
    g_safety.timeout_triggered = 0;
    g_safety.current_active_zone = 0;
}

// 检查是否允许操作
uint8_t safety_check_operation(uint8_t zone) {
    uint32_t now = get_timestamp_ms();
    
    // 1. 检查全局互斥锁
    if (g_safety.is_processing) {
        return 0;  // 正在处理中，禁止新操作
    }
    
    // 2. 检查区域互斥
    if (g_safety.current_active_zone != 0 && g_safety.current_active_zone != zone) {
        return 0;  // 其他区域正在操作
    }
    
    // 3. 检查冷却时间（软件防抖）
    if (now - g_safety.last_operation_time < SAFETY_COOLDOWN_MS) {
        return 0;  // 冷却中，禁止操作
    }
    
    // 4. 检查操作节流限流
    if (now - g_safety.last_second_timestamp >= 1000) {
        // 新的一秒，重置计数器
        g_safety.operations_this_second = 0;
        g_safety.last_second_timestamp = now;
    }
    
    if (g_safety.operations_this_second >= SAFETY_MAX_PER_SECOND) {
        return 0;  // 超过每秒最大操作数
    }
    
    // 更新操作记录
    g_safety.last_operation_time = now;
    g_safety.operations_this_second++;
    g_safety.current_active_zone = zone;
    
    return 1;  // 允许操作
}

// 标记操作开始
void safety_start_operation(void) {
    g_safety.is_processing = 1;
    g_safety.operation_start_time = get_timestamp_ms();
    g_safety.timeout_triggered = 0;
}

// 标记操作结束
void safety_end_operation(void) {
    g_safety.is_processing = 0;
    g_safety.current_active_zone = 0;
}

// 检查是否超时
uint8_t safety_check_timeout(void) {
    if (g_safety.timeout_triggered) {
        return 1;  // 已经触发超时
    }
    
    uint32_t now = get_timestamp_ms();
    if (now - g_safety.operation_start_time >= SAFETY_TIMEOUT_MS) {
        g_safety.timeout_triggered = 1;
        return 1;  // 超时
    }
    
    return 0;  // 正常
}

// 强制重置防护状态
void safety_force_reset(void) {
    safety_init();
}

// 获取当前防护状态
SafetyProtection* safety_get_state(void) {
    return &g_safety;
}
