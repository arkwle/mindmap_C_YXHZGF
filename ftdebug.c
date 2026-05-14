#include "ft2build.h"
//#include FT_FREETYPE_H
//#include FT_INTERNAL_DEBUG_H
#include <freetype/freetype.h>
#include <freetype/internal/ftdebug.h>

FT_BASE_DEF( void )
ft_debug_init( void )
{
    /* 空实现，不进行调试输出 */
}

FT_BASE_DEF( FT_Int )
FT_Trace_Get_Count( void )
{
    return 0;
}

FT_BASE_DEF( const char * )
FT_Trace_Get_Name( FT_Int  idx )
{
    FT_UNUSED( idx );
    return NULL;
}

FT_BASE_DEF( void )
FT_Trace_Disable( void )
{
    /* 空实现 */
}

FT_BASE_DEF( void )
FT_Trace_Enable( void )
{
    /* 空实现 */
}