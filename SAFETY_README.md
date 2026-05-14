# 嵌入式系统防护措施

## 已添加的防护措施

### 1. 软件防抖 (Cooldown)
- **实现**: 操作冷却时间200ms
- **作用**: 防止快速重复点击导致的资源耗尽
- **配置**: `SAFETY_COOLDOWN_MS = 200`

### 2. 操作节流限流 (Throttling)
- **实现**: 每秒最多10次操作
- **作用**: 防止系统过载
- **配置**: `SAFETY_MAX_PER_SECOND = 10`

### 3. 全局状态互斥锁 (Mutex)
- **实现**: 操作期间禁止其他操作
- **作用**: 防止并发操作导致的竞争条件

### 4. 区域互斥独占 (Zone Lock)
- **实现**: 按界面区域锁定操作
- **作用**: 防止界面切换时的混乱
- **区域**: 主界面(1)、思维导图(2)、结构框图(3)

### 5. 熔断超时机制 (Timeout)
- **实现**: 操作超5秒强制退出
- **作用**: 防止死循环和长耗时操作阻塞
- **配置**: `SAFETY_TIMEOUT_MS = 5000`

## 修改的文件

### 新增文件
1. `safety_protection.h` - 防护模块头文件
2. `safety_protection.c` - 防护模块实现

### 修改文件
1. `main.c` - 初始化防护系统
2. `call_back.c` - 界面切换和缩放添加防护
3. `node_struct.c` - 思维导图操作添加防护
4. `structure_diagram.c` - 结构框图操作添加防护

## 防护API

```c
// 初始化
void safety_init(void);

// 检查是否允许操作
uint8_t safety_check_operation(uint8_t zone);

// 标记操作开始
void safety_start_operation(void);

// 标记操作结束
void safety_end_operation(void);

// 检查是否超时
uint8_t safety_check_timeout(void);

// 强制重置
void safety_force_reset(void);
```

## 使用示例

```c
void some_callback(lv_event_t *e) {
    // 1. 检查是否允许操作
    if (!safety_check_operation(ZONE_STRUCTURE)) return;
    
    // 2. 标记操作开始
    safety_start_operation();
    
    // 3. 执行操作...
    do_something();
    
    // 4. 在耗时操作中检查超时
    if (safety_check_timeout()) {
        safety_end_operation();
        return;
    }
    
    // 5. 所有返回点都要标记结束
    safety_end_operation();
}
```

## 注意事项

1. 每个回调函数都应该有完整的防护包裹
2. 所有early return都必须调用safety_end_operation()
3. 拖动操作可以不使用全局锁，但需要防抖
4. 文件操作必须检查超时
