# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an embedded GUI application for the **GD32H759IM** microcontroller (Cortex-M7, 300MHz) featuring a mind map editor and structure diagram editor. The project runs on custom hardware with a 1024x600 RGB LCD and touch screen.

## Build System

**Keil MDK (uVision) project** - No command-line build available. Use Keil uVision IDE:

1. Open `TemplateProject.uvprojx` in Keil uVision
2. Build: Project → Build Target (F7)
3. Flash: Flash → Download (F8)
4. Debug: Debug → Start/Stop Debug Session (Ctrl+F5)

**Toolchain**: ARM Compiler 5 (ARMCC), not ARM Compiler 6 (ARMCLANG)

## Architecture

```
Application Layer
├── main.c           - Entry point, system/LVGL init
├── initiation.c     - Screen creation (main, thinking, structure)
├── node_struct.c    - Mind map node tree, drag/drop, image insertion
├── structure_diagram.c - Structure diagram components (shapes, connections)
├── call_back.c      - LVGL event callbacks
└── mindset.h        - Core data structures (Node, Component)

Hardware Abstraction (Drivers/)
├── sys.c            - System init, MPU config, DMA, debug UART, delay
├── LCD_tli.c        - TLI (LCD controller) driver
├── exmc_sdram.c     - SDRAM initialization (32MB at 0xC0000000)
├── sdcard.c         - SD card via SDIO
├── touch_gtxx.c     - Touch screen driver (GT series)
├── heap_4.c         - FreeRTOS-style heap allocator
└── sdram_malloc.h   - Wrapper: sdram_malloc() / sdram_free()

GUI Framework
└── lvgl/            - LVGL v8.3.11 (lightweight embedded GUI)
    ├── lv_conf.h    - LVGL config (16-bit color, 48KB heap)
    └── examples/porting/ - Display/input device porting
        ├── lv_port_disp_template.c - Display driver (double buffer, DMA)
        └── lv_port_indev_template.c - Touch input driver
```

## Key Data Structures

**Mind Map Node** (`mindset.h`):
```c
typedef struct Node {
    lv_obj_t *node;          // LVGL object
    lv_obj_t *label;         // Text label
    int x, y;                // Center coordinates
    int level;               // Depth in tree
    struct Node *parent;
    struct Node **children;  // Dynamic array of children
    int child_count;
    lv_obj_t *parent_line;   // Connection line to parent
} Node;
```

**Structure Diagram Component** (`mindset.h`):
```c
typedef struct Component {
    int id;
    lv_obj_t *obj, *label;
    ComponentType type;      // RECTANGLE, DIAMOND, PARALLELOGRAM, etc.
    int x, y, width, height;
    float scale;
} Component;
```

## Memory Layout

- **SDRAM**: 32MB at `0xC0000000` (GMEM_BASE), used for frame buffer and heap
- **Frame Buffer**: 1024×600×2 bytes (RGB565) at SDRAM base
- **LVGL Heap**: 48KB internal, configured in `lv_conf.h`
- **Application Heap**: ~30MB in SDRAM via `sdram_malloc()`

## Display Driver Notes

- TLI controller outputs directly to SDRAM frame buffer
- Double buffering with DMA for LVGL flush operations
- Display resolution: 1024×600, 16-bit RGB565
- Use `graphic_dma_copy()` for fast memory-to-memory transfers

## File System

- FATFS mounted at `0:/` (SD card)
- Used for: loading images (`Logo.bin`), save/load projects
- File format for images: 4-byte header (width, height, reserved) + pixel data

## Chinese Language Support

- Custom font: `chinese_font_24` (24-pixel height)
- Pinyin IME available: `lv_ime_pinyin` (LVGL extension)
- Apply font to objects: `lv_obj_set_style_text_font(obj, &chinese_font_24, 0)`

## Common Development Tasks

**Adding a new screen**:
1. Create screen object in `initiation.c`: `lv_obj_create(NULL)`
2. Add UI elements and callbacks
3. Create switch callback function
4. Register with `lv_obj_add_event_cb(btn, callback, LV_EVENT_CLICKED, NULL)`

**Adding a new component type** (structure diagram):
1. Add type to `ComponentType` enum in `mindset.h`
2. Add button info to `component_btns[]` array in `structure_diagram.c`
3. Handle drawing in `create_component()` function

**Memory allocation**:
- Small objects: use LVGL's `lv_mem_alloc()` or standard `malloc()`
- Large buffers (images, data): use `sdram_malloc()` / `sdram_free()`

## Interrupt Handlers

- `SysTick_Handler`: Calls `lv_tick_inc(1)` for LVGL timing
- `DMA0_Channel0_IRQHandler`: Handles graphics DMA transfer completion
- Other handlers in `gd32h7xx_it.c` are mostly infinite loops (not used)

## Peripheral Configuration

- **UART7** (PJ8/PJ9): Debug output at 115200 baud, `printf()` redirected here
- **TIMER31_CH3** (PG3): PWM backlight control
- **EXMC SDRAM**: 32MB, configured via MPU with full access
- **SDIO**: SD card interface
- **I2C**: Touch screen communication
## 图片插入功能是从SD卡中读取bin文件
## 本工程为嵌入式开发项目,以LVGLV8.3.11版本
## 图片的形式为cf_true_color_alpha 以RGB565格式存储每个像素是三字节的包括一字节的透明度,图片编译时请注意
## 本工程使用Keil MDK (uVision)编译,编译输出为TemplateProject.uvprojx