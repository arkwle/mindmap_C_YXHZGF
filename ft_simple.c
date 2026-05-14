/* ft_simple.c - 最简化的文件操作实现 */
#include "ff.h"
#include <stddef.h>

/* 使用静态变量，一次只能打开一个文件（够用了） */
static FIL current_file;

/* 最简单的文件打开函数 - 只支持只读模式 */
FIL* simple_fopen(const char* filename, const char* mode)
{
    /* 只处理读模式 */
    if (mode[0] != 'r') {
        return NULL;  /* 不支持写模式 */
    }
    
    /* 打开文件（只读） */
    if (f_open(&current_file, filename, FA_READ) == FR_OK) {
        return &current_file;
    }
    
    return NULL;
}
