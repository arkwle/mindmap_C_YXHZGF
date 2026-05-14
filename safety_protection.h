#ifndef SAFETY_PROTECTION_H
#define SAFETY_PROTECTION_H

#include <stdint.h>

// 防护配置
#define SAFETY_COOLDOWN_MS        200     // 操作冷却时间（毫秒）
#define SAFETY_MAX_PER_SECOND     10      // 每秒最大操作数
#define SAFETY_TIMEOUT_MS         5000    // 操作超时时间（毫秒）

// 防护状态结构体
typedef struct {
    // 软件防抖/冷却时间
    uint32_t last_operation_time;
    
    // 操作节流限流
    uint8_t operations_this_second;
    uint32_t last_second_timestamp;
    
    // 全局状态互斥锁
    uint8_t is_processing;        // 0=空闲, 1=处理中
    
    // 熔断超时机制
    uint32_t operation_start_time;
    uint8_t timeout_triggered;
    
    // 区域互斥（用于多个界面）
    uint8_t current_active_zone;  // 0=无, 1=主界面, 2=思维导图, 3=结构框图
} SafetyProtection;

// 初始化防护系统
void safety_init(void);

// 检查是否允许操作（防抖+限流+互斥）
// 返回值：0=禁止操作，1=允许操作
uint8_t safety_check_operation(uint8_t zone);

// 标记操作开始（设置互斥锁+开始超时计时）
void safety_start_operation(void);

// 标记操作结束（释放互斥锁）
void safety_end_operation(void);

// 检查是否超时（在耗时操作中定期调用）
// 返回值：0=正常，1=超时
uint8_t safety_check_timeout(void);

// 强制重置防护状态（紧急情况用）
void safety_force_reset(void);

// 获取当前防护状态（用于调试）
SafetyProtection* safety_get_state(void);

#endif
