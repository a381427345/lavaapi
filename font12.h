#if _USE_DEVICE_TYPE == 0
#define _USE_FONT12_TYPE    0
#else
#define _USE_FONT12_TYPE    2   //0:名人API获取  1:外部读文件  2:使用数组
#endif
#define _USE_FONT16_TYPE    _USE_FONT12_TYPE    //注释掉:用12号字代替16号字, 不注释:使用真实16号字

#if     _USE_FONT12_TYPE == 0
#define _USE_FONT12_FILE    0
#define _font12     -1
#define _font16     -1
#define font_seek(fp, pos, seek_set)
#define font_read(dest, size, n, fp)

#elif   _USE_FONT12_TYPE == 1
#define _USE_FONT12_FILE    1
#define _font12     NULL
#define _font16     NULL
#define font_seek(fp, pos, seek_set)    lava_fseek((long)fp, pos, seek_set)
#define font_read(dest, size, n, fp)    lava_fread(dest, size, n, (long)fp)

#else
#define _USE_FONT12_FILE    0
#include "font_data.h"

static long _font_pos = 0;
long font_seek(void* fp, long pos, int seek_set)
{
    if (seek_set == SEEK_SET)
    {
        _font_pos = pos;
    }
    return pos;
}

short font_read(void* dest, short size, short n, void* fp)
{
	size *= n; 
    memcpy(dest, (char*)fp + _font_pos, size);
	return size;
}
#endif

#ifdef  _USE_FONT16_TYPE
#define _USE_FONT16_FILE    _USE_FONT12_FILE
#endif
