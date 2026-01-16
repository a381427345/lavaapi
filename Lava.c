#define __FILE_LAVA_C
#include "define_device.h"
#include <stdio.h>
#include <stdarg.h> //printf需要
#include <string.h> //strchr需要
#include "lava.h"
#include "font12.h"
#include "ime2gb.h"

#if _USE_DEVICE_TYPE == 0       //MJ6x88
#define FILE_P                  int //FILES*
#define FOPEN_ERROR             -1
#define fopen_rb(fn)            FileOpen((u8*)fn, FILEMODE_READONLY)
#define fclose(fp)              FileClose(fp)
#define fseek(fp,pos,set)       FileSeek(fp, pos, set)
#define ftell(fp)               FileTell(fp)
#define fread(buf,size,n,fp)    FileRead(fp, buf, n * size)
#define fwrite(buf,size,n,fp)   FileWrite(fp, buf, n * size)
#define flength(fp)             FileLength(fp)
#elif _USE_DEVICE_TYPE == 1       //BBK9288
#define FILE    FS_FILE
#define fopen   fs_fopen
#define fclose  fs_fclose
#define fseek   fs_fseek
#define ftell   fs_ftell
#define fread   fs_fread
#define fwrite  fs_fwrite
#define feof    fs_feof
#elif _USE_DEVICE_TYPE == 2     //NP9588
#define fopen   fsfopen
#define fclose  fsfclose
#define fseek   fsfseek
#define ftell   fsftell
#define fread   fsfread
#define fwrite  fsfwrite
#define feof    fsfeof
int write(addr s, u8 c)
{
    *s = c;
    return 0;
}
#endif

#if _USE_DEVICE_TYPE != 0       //!MJ6x88
#define FILE_P                  FILE*
#define FOPEN_ERROR             NULL
#if _USE_DEVICE_TYPE == 2
static int _convert_path(char* dst, const char* src, int max_len);
FILE* fopen_rb(const char* fn)
{
    char fpath[256];
    _convert_path(fpath, fn, sizeof(fpath));
    return fopen(fpath, "rb");
}
#else
#define fopen_rb(fn)            fopen(fn, "rb")
#endif
static u32 flength(FILE_P fp)
{
    u32 last_pos, flen;
    last_pos = ftell(fp);
    fseek(fp, 0, SEEK_END);
    flen = ftell(fp);
    fseek(fp, last_pos, SEEK_SET);
    return flen;
}
#endif

#if _USE_DEVICE_TYPE == 0       //MJ6x88
#define _USE_SOUND              1
#define _USE_TIMER              1
#elif _USE_DEVICE_TYPE == 1     //BBK9288
#define _USE_SOUND              1
#define _USE_TIMER              0
#define VoiceHandle     AUDIOHANDLE
#define VoiceOpen       AudioOpen
#define VoiceClose      AudioClose
#define VoiceStop       AudioStop
#define VoicePause      AudioPause
#define VoiceResume     AudioResume
#else
#define _USE_SOUND              0
#define _USE_TIMER              0
#endif

u8 _lava_usr_str[32] = "";
#if _USE_DEVICE_TYPE >= 2
#if _USE_DEVICE_TYPE == 2
#define _LAVA_ROOT  "D:\\"
#else
#define _LAVA_ROOT  "\\"
#endif
static u8 _lava_path[128] = _LAVA_ROOT;
#endif

enum
{
    _CPU_PC,
    _CPU_6X88,
    _CPU_6000
};

#define SCREEN_6000_ADDR        ((volatile u8*)0x02000000)//((volatile u8*)0x0380000)   //显缓
//#define SCREEN_6000_REG         (*(volatile u8*)0x039FFE2)    //模式
//#define SCREEN_6000_1BPP        0x00
//#define SCRREN_6000_4BPP        0x80

#define SCREEN_6X88_ADDR        ((volatile u8*)0x03C0000)   //显缓
#define SCREEN_6X88_REG         (*(volatile u16*)0x0380200) //模式
#define SCREEN_6X88_1BPP        0x10
#define SCREEN_6X88_2BPP        0x11
#define SCREEN_6X88_4BPP        0x02
#define RTC_6X88_256HZ          (*(volatile u8*)0x40153)
#define RTC_6X88_SEC            (*(volatile u8*)0x40154)
#define RTC_6X88_MIN            (*(volatile u8*)0x40155)
#define RTC_6X88_HOUR           (*(volatile u8*)0x40156)
#define RTC_6X88_DAYS           (*(volatile u8*)0x40157 | *(volatile u8*)0x40158 << 8)
#define RTC_6X88_DHMS           (*(volatile u32*)0x40154)
#define RTC_6X88_DAY_H8         (*(volatile u8*)0x40158)
#define RTC_6X88_TICK()         ((RTC_6X88_DAYS * (3600ul * 24) + RTC_6X88_HOUR * 3600ul + RTC_6X88_MIN * 60 + RTC_6X88_SEC) * 256 + RTC_6X88_256HZ)

#if _USE_DEVICE_TYPE <= 2
#define LOCKUP_TABLE(offset,r,g,b)              \
 (*(u16 *)(0x0380400+offset*4)=r|(g<<8));   \
 (*(u16 *)(0x0380400+offset*4+2)=b)             \

#if _USE_DEVICE_TYPE <= 1
static u8 gray_table[16] = {0, 4, 8, 12, 16, 19, 20, 24, 28, 32, 36, 40, 44, 48, 52, 63};
#else
static u8 gray_table[16] = {63, 62, 61, 59, 57, 54, 51, 43, 39, 35, 30, 25, 19, 13, 7, 0};
#endif
static void SetLookupTable()
{
    int i;
    for (i = 0; i < 16; i++)
    {
        s32 gray = gray_table[i] << 2;
        LOCKUP_TABLE(i,gray,gray,gray);
    }
}
#endif


static struct TIME _time;

#define _COMPILER_BIGEDIAN  0
#if _COMPILER_BIGEDIAN == 0
typedef union
{
    struct
    {
        u8 ByteL;
        u8 ByteH;
    } B;
    u16 Word;
}   WORD_T;
#define READ_BU16(addr)     (u16)(*(u8*)(addr) << 8 | *(u8*)(addr+1))

typedef union
{
    struct
    {
        u8 ByteLL;
        u8 ByteLH;
        u8 ByteHL;
        u8 ByteHH;
    } B;
    u32 Word32;
}   WORD32_T;
#define GET_BU32(dst, addr) {dst.B.ByteHH = ((u8*)addr)[0]; dst.B.ByteHL = ((u8*)addr)[1]; dst.B.ByteLH = ((u8*)addr)[2]; dst.B.ByteLL = ((u8*)addr)[3]; }

#else

typedef union
{
    struct
    {
        u8 ByteH;
        u8 ByteL;
    } B;
    u16 Word;
}   WORD_T;
#define READ_BU16(addr)     (u16)(*(u16*)(addr))

typedef union
{
    struct
    {
        u8 ByteHH;
        u8 ByteHL;
        u8 ByteLH;
        u8 ByteLL;
    } B;
    u32 Word32;
}   WORD32_T;
#define GET_BU32(dst, addr) dst.B.Word32 = *(u32*)(addr)
#endif

#define LCD_VRAM_WIDTH      320 //LAVA显缓允许最大分辨率
#define LCD_VRAM_HEIGHT     240

#define LCD_X0          0//((LCD_VRAM_WIDTH - _lcd_w) / 2)
#define LCD_Y0          0//((LCD_VRAM_HEIGHT - _lcd_h) / 2)
#define LCD_BUF_ADD     0//(LCD_VRAM_WIDTH / 8 * LCD_Y0 + LCD_X0 / 8)
#define LCD_VRAM_WB     _lcd_wb//(LCD_VRAM_WIDTH/8)

u8 _LCD_MEM[(LCD_VRAM_WIDTH / 2) * LCD_VRAM_HEIGHT];
u8 _LCD_BUF[(LCD_VRAM_WIDTH / 2) * LCD_VRAM_HEIGHT];
u8* LCD_MEM = _LCD_MEM;
u8* LCD_BUF = _LCD_BUF;

const u8* _pLAVA = NULL;
u16 _lcd_w, _lcd_h, _lcd_wb;
u16 _lava_graph_mode, _force_graph_mode;
u16 _bgcolor, _fgcolor;
u8 _lava_printf_cls;
volatile u8 _EmuRunning;

#if _USE_SOUND != 0
u8 _lava_wav_mask = 0;
u8 _lava_snd_pause;
u8 _lava_snd_fid = 0;
char _lava_snd_fname[128];
VoiceHandle _lava_snd = 0;
long _lava_sndplay_base;
u32 _lava_sndplay_base_time;
#endif

static u8 r_shift, and_mask, _maskc;
static u8 _cpu_type;
static u8 _DrawType;
static u8* Lcd_Dst;
static u8* _HW_GBUF = NULL;
#define FILES_MAX   (3 + _USE_FONT12_FILE + _USE_FONT16_FILE)  //标准是3个, 使用字体文件时自动+1
static FILE_P _fp[FILES_MAX];   //fp
static u32 _fbase[FILES_MAX];
static u32 _flen[FILES_MAX];
// 文件缓存使用, 2KB * 32 * 4 = 256KB
#if _USE_DEVICE_TYPE == 0
#define FCACHE_MAX      32
#define FCACHE_SIZE     2048
#else
#define FCACHE_MAX      64
#define FCACHE_SIZE     4096
#endif

typedef struct
{
    s32 flen;
    s32 fpos;
    s32 flush_len;
    u8  cpos;
    u8  is_ramfile;
    u8  mode;
    u8  _3;
    u32 faddr[FCACHE_MAX];
    u8 fbuf[FCACHE_MAX][FCACHE_SIZE];
} FCACHE_T;
static FCACHE_T _fcache[FILES_MAX];
//
static u8 is_printf = 0/*FALSE*/;
static u8 need_update_lcd = 0;
static u8 pfont_w, pfont_h, pfont_size;
static int locate_x, locate_y;
static FILE* _font12_fp = (FILE*)_font12;
static FILE* _font16_fp = (FILE*)_font16;
LAVA_SYSTEM_T System;

static const u8 byte_mask[8+1] =
{   //[0]:0x00       [1]:0x80       [2]:0xC0       [3]:0xE0       [4]:0xF0       [5]:0xF8      [6]:0xFC        [7]:0xFE     [8]:0xff
    (u8)(0xff<<8), (u8)(0xff<<7), (u8)(0xff<<6), (u8)(0xff<<5), (u8)(0xff<<4), (u8)(0xff<<3), (u8)(0xff<<2), (u8)(0xff<<1), 0xff
};

static const u16 sin90[] =
{
    0,18,36,54,71,89,107,125,               //0~7
    143,160,178,195,213,230,248,265,        //8~15
    282,299,316,333,350,367,384,400,        //16~23
    416,433,449,465,481,496,512,527,        //24~31
    543,558,573,587,602,616,630,644,        //32~39
    658,672,685,698,711,724,737,749,        //40~47
    761,773,784,796,807,818,828,839,        //48~55
    849,859,868,878,887,896,904,912,        //56~63
    920,928,935,943,949,956,962,968,        //64~71
    974,979,984,989,994,998,1002,1005,      //72~79
    1008,1011,1014,1016,1018,1020,1022,1023,//80~87
    1023,1024,1024                          //88~90
};

static u16 const crc16_table[] =
{
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50a5, 0x60c6, 0x70e7,
    0x8108, 0x9129, 0xa14a, 0xb16b, 0xc18c, 0xd1ad, 0xe1ce, 0xf1ef,
};

long lava_Crc16(const u8* mem, short len)
{
    u16 crc16 = 0;
    while (len-- > 0)
    {
        u8 data, tmp;
        data = *mem++;
        tmp = (u8)((crc16 >> 12) & 0x0f);
        crc16 <<= 4;
        crc16 ^= crc16_table[(data >> 4) ^ tmp];
        tmp = (u8)((crc16 >> 12) & 0x0f);
        crc16 <<= 4;
        crc16 ^= crc16_table[(data & 0x0f) ^ tmp];
    }
    return (u32)crc16;
}

void lava_Beep(void)
{
}

#if _USE_DEVICE_TYPE == 0
#define _USE_CPU_2X     1
#define _IS_6388()      (_cpu_type == _CPU_6X88 && _0x3A0208 != 0x00)
#else
#define _USE_CPU_2X     0
#define _IS_6388()      0
#endif

static u8 _0x380200, _0x300f30, _0x300f31, _0x300f32, _0x300f34, _0x300f39, _0x3A0208, _0x3A0210, _0x4813A, _0x4813C, _0x4813E;
static u16 _0x48122, _0x4812A;
static u8 _cpu_2x_enabled = 0;
static u8 _cpu_keep_mask = 0;

#if     _USE_CPU_2X == 0
#define _cpu_init()
#define _cpu_1x()
#define _cpu_2x()
#define _cpu_backup()
#define _cpu_restore()
#else
static void _cpu_1x(void)
{
    if (_cpu_type == _CPU_6X88 && !_cpu_keep_mask)
    {
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f31 = 00;
        *(volatile u8*)0x3A0208 = 0x00; //等待周期
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f34 = (_cpu_2x_enabled || _0x3A0208 != 0x00) ? 0x80 : 0x81; //2x模式或者6388提高LCDC频率
    }
}

static void _cpu_2x(void)
{
    if (_cpu_type == _CPU_6X88 && !_cpu_keep_mask && _cpu_2x_enabled)
    {
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f34 = 0x81; //恢复酟CDC频率
        *(volatile u8*)0x3A0208 = 0x02; //等待周期
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f31 = 01;
    }
}

static void _cpu_init(void)
{
    if (_cpu_type == _CPU_6X88)
    {
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f30 = 0x02;
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f31 = 0x00;
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f32 = 0x01;
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f34 = 0x81;
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f39 = 0x03;
        *(volatile u8*)0x3A0208 = 0x00;
        //
        *(volatile u8*)0x3A0210 = 0x0b; //0x0b: SDRAM高性能, 0x03:SDRAM低性能, SDRAM 0等待时不可以开高性能
        *(volatile u8*)0x4813A = 0x08;
        *(volatile u8*)0x4813C = 0x02;
        *(volatile u8*)0x4813E = 0x2A;
        //
        *(volatile u16*)0x48122 = 0x0001;
        *(volatile u16*)0x4812A = 0x0140;
    }
}

static void _cpu_backup(void)
{
    if (_cpu_type == _CPU_6X88)
    {
        _0x380200 = *(volatile u8*)0x380200; //disp mode
        //
        _0x300f30 = *(volatile u8*)0x300f30; //SYS PSC
        _0x300f31 = *(volatile u8*)0x300f31; //00:x1 sys,   01:x2
        _0x300f32 = *(volatile u8*)0x300f32; //01:bus=pll,  00:osc3
        _0x300f34 = *(volatile u8*)0x300f34; //LCD刷新率
        _0x300f39 = *(volatile u8*)0x300f39; //ivram & sdram mode, 03:x1, 00:x2
        _0x3A0208 = *(volatile u8*)0x3A0208; //sdram等待周期
        _0x3A0210 = *(volatile u8*)0x3A0210; //sdram高性能
        _0x4813A = *(volatile u8*)0x4813A;   //x2 speed
        _0x4813C = *(volatile u8*)0x4813C;   //area read hold cycle
        _0x4813E = *(volatile u8*)0x4813E;   //area x2 speed
        _0x48122 = *(volatile u16*)0x48122;  //
        _0x4812A = *(volatile u16*)0x4812A;  //
        //
        _cpu_init();
    }
}

static void _cpu_restore(void)
{
    if (_cpu_type == _CPU_6X88)
    {
        if (*(volatile u8*)0x3A0208 < _0x3A0208)
        {
            *(volatile u8*)0x3A0208 = _0x3A0208;
        }
        *(volatile u16*)0x4812A = _0x4812A;
        *(volatile u16*)0x48122 = _0x48122;
        //
        *(volatile u8*)0x4813E = _0x4813E;
        *(volatile u8*)0x4813C = _0x4813C;
        *(volatile u8*)0x4813A = _0x4813A;
        *(volatile u8*)0x3A0210 = _0x3A0210;
        //
        //
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f39 = _0x300f39;
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f34 = _0x300f34;
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f32 = _0x300f32;
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f31 = _0x300f31;
        *(volatile u8*)0x300f2f = 0x96; *(volatile u8*)0x300f30 = _0x300f30;
        *(volatile u8*)0x3A0208 = _0x3A0208;
        //
        *(volatile u8*)0x380200 = _0x380200; //disp mode
    }
}
#endif

short Sin(short deg)
{
    deg = (deg &0xffff) % 360;
    if (deg < 90)
    {
        deg = sin90[deg];
    }
    else if (deg < 180)
    {
        deg = sin90[180-deg];
    }
    else if (deg < 270)
    {
        deg = 0-sin90[deg - 180];
    }
    else
    {
        deg = 0-sin90[360-deg];
    }
    return deg;
}

short Cos(short deg)
{
    deg = (deg &0xffff) % 360;
    if (deg >= 270)
    {
        deg -= 270;
    }
    else
    {
        deg += 90;
    }
    if (deg < 90)
    {
        deg = sin90[deg];
    }
    else if (deg < 180)
    {
        deg = sin90[180-deg];
    }
    else if (deg < 270)
    {
        deg = 0-sin90[deg - 180];
    }
    else
    {
        deg = 0-sin90[360-deg];
    }
    return deg;
}

static long _rand_seed;

void lava_srand(unsigned long seed)
{
    _rand_seed = seed;
}

short lava_rand(void)
{
    _rand_seed = _rand_seed * 22695477UL + 1;
    return (_rand_seed>>16) & 0x7fff;
}

static s16 clip_type;
static s16 clip_buf_x0 = 0, clip_buf_y0 = 0, clip_buf_x1 = 0, clip_buf_y1 = 0;
static s16 clip_lcd_x0 = 0, clip_lcd_y0 = 0, clip_lcd_x1 = 0, clip_lcd_y1 = 0;
static void update_clip(s16 x0, s16 y0, s16 x1, s16 y1)
{
    if (clip_type == 0)
    {// LCD_BUF
        if (x0 < clip_buf_x0) clip_buf_x0 = x0;
        if (y0 < clip_buf_y0) clip_buf_y0 = y0;
        if (x1 > clip_buf_x1) clip_buf_x1 = x1;
        if (y1 > clip_buf_y1) clip_buf_y1 = y1;
    }
    else
    {
        if (x0 < clip_lcd_x0) clip_lcd_x0 = x0;
        if (y0 < clip_lcd_y0) clip_lcd_y0 = y0;
        if (x1 > clip_lcd_x1) clip_lcd_x1 = x1;
        if (y1 > clip_lcd_y1) clip_lcd_y1 = y1;
    }
}

static void SetDrawDest(u8 type)
{
    u8* dest;
    if (type & DRAW_SCREEN)
    {
        need_update_lcd = 1;
        clip_type = 1;
        dest = LCD_MEM;
    }
    else
    {
        clip_type = 0;
        dest = LCD_BUF;
    }
    Lcd_Dst = dest + LCD_BUF_ADD;
}

static void Lcd_DrawLineH(s16 x0, s16 y0, s16 x1)
{// debug
    u8* lcd_dst;
    u8 mask1, mask2, maskc;
    
    if (y0 < 0 /*|| y0 >= _lcd_h */|| x0 >= _lcd_w) return;
    if (y0 >= _lcd_h)
    {
        y0 = _lcd_h - 1; //与wqx保持一致
    }
    if (x0 < 0)
    {
        x0 = 0;
    }
    if (x1 >= _lcd_w)
    {
        x1 = _lcd_w - 1;
    }
    x1++;
    //
    lcd_dst = Lcd_Dst + y0*LCD_VRAM_WB + (x0 >> r_shift);
    //
    mask1 = (u8)~byte_mask[(x0 & and_mask) << (3 - r_shift)];
    mask2 = byte_mask[(x1 & and_mask) << (3 - r_shift)];
    //
    if ((x0 & ~and_mask) == (x1 & ~and_mask))
    {
        mask1 &= mask2;
        mask2 = 0;
    }
    // 头
    if (mask1 != 0xff)
    {
        maskc = mask1 & _maskc;
        if (_DrawType == 2)
            *lcd_dst++ ^= maskc;
        else
            *lcd_dst++ = *lcd_dst & ~mask1 | maskc;
        x0 += (and_mask + 1) - (x0 & and_mask);
    }
    // 中间
    maskc = _maskc;
    x0 = (x1 - x0) >> r_shift; //负数右移仍为负数
    if (_DrawType == 2)
        while(x0-- > 0) { *lcd_dst++ ^= maskc; }
    else
        while(x0-- > 0) { *lcd_dst++ = maskc; }
    // 尾
    if (mask2 != 0)
    {
        maskc = mask2 & _maskc;
        if (_DrawType == 2)
            *lcd_dst ^= maskc;
        else
            *lcd_dst = *lcd_dst & ~mask2 | maskc;
    }
}

static void Lcd_DrawLineV(s16 x0, s16 y0, s16 y1)
{// debug
    u8 mask, maskc;
    u8* lcd_dst;
    if (x0 < 0 /*|| x0 >= _lcd_w */|| y0 >= _lcd_h) return;
    if (x0 >= _lcd_w)
    {
        x0 = _lcd_w - 1; //与wqx保持一致
    }
    if (y0 < 0 )
    {
        y0 = 0;
    }
    if (y1 >= _lcd_h)
    {
        y1 = _lcd_h - 1;
    }
    //
    lcd_dst = Lcd_Dst + y0*LCD_VRAM_WB + (x0 >> r_shift);
    mask = byte_mask[_lava_graph_mode] >> ((x0 & and_mask) * _lava_graph_mode);
    maskc = mask & _maskc;
    if (_DrawType == 2)
        while(y0++ <= y1) { *lcd_dst ^= maskc; lcd_dst += LCD_VRAM_WB; }
    else
        while(y0++ <= y1) { *lcd_dst = *lcd_dst & ~mask | maskc; lcd_dst += LCD_VRAM_WB; }
}

static void Lcd_DrawPixel(s16 x0, s16 y0)
{
    if ((u16)x0 < _lcd_w && (u16)y0 < _lcd_h)
    {
        u8* lcd_dst = Lcd_Dst + y0*LCD_VRAM_WB + (x0 >> r_shift);
        //u8 mask = BIT(7 - (x0 & 7));
        u8 mask = byte_mask[_lava_graph_mode] >> ((x0 & and_mask) * _lava_graph_mode);
        u8 maskc = mask & _maskc;
        if (_DrawType == 2)
            *lcd_dst ^= maskc;
        else
            *lcd_dst = *lcd_dst & ~mask | maskc;
    }
}

static void Lcd_DrawLine(s16 x0, s16 y0, s16 x1, s16 y1)
{
    s16 dx, dy;
    s16 ty;
    s16 dx2, dy2;
    s16 fraction;
    //
    if (x1 < x0)
    {
        ty=x1; x1=x0; x0=ty;
        ty=y1; y1=y0; y0=ty;
    }
    Lcd_DrawPixel(x0, y0);
    if (x0 == x1 && y0 == y1)
    {
        return;
    }
    dx = x1-x0;
    dy = y1-y0;
    ty = 1;
    if (y1 < y0)
    {
        dy = -dy;
        ty = -1;
        update_clip(x0,y1,x1,y0);
    }
    else
    {
        update_clip(x0,y0,x1,y1);
    }

    dy2 = dy*2;
    dx2 = dx*2;
    if (dx > dy)
    {
        fraction = dy2-dx;
        while (x0 != x1)
        {
            if (fraction >= 0)
            {
                y0 += ty;
                fraction -= dx2;
            }
            fraction += dy2;
            x0++;
            Lcd_DrawPixel(x0,y0);
        }
    }
    else
    {
        fraction = dx2-dy;
        while (y0 != y1)
        {
            if (fraction >= 0)
            {
                x0++;
                fraction -= dy2;
            }
            fraction += dx2;
            y0 += ty;
            Lcd_DrawPixel(x0,y0);
        }
    }
}

static void Lcd_DrawRect(s16 x0, s16 y0, s16 x1, s16 y1)
{
    s16 t0;
    if (x0 > x1)
    {
        t0 = x0;
        x0 = x1;
        x1 = t0;
    }
    if (y0 > y1)
    {
        t0 = y0;
        y0 = y1;
        y1 = t0;
    }
    update_clip(x0,y0,x1,y1);
    Lcd_DrawLineH(x0,y0, x1);
    Lcd_DrawLineH(x0,y1, x1);
    Lcd_DrawLineV(x0,y0, y1);
    Lcd_DrawLineV(x1,y0, y1);
}

static void Lcd_FillRect(s16 x0, s16 y0, s16 x1, s16 y1)
{
    s16 t0;
    if (x0 > x1)
    {
        t0 = x0;
        x0 = x1;
        x1 = t0;
    }
    if (y0 > y1)
    {
        t0 = y0;
        y0 = y1;
        y1 = t0;
    }
    update_clip(x0,y0,x1,y1);
    //ScrRectFill(&(SCR_RECT){{x0,y0,x1,y1}}, ScrRect, _DrawType); //TI89 API
    while (y0 <= y1)
    {
        Lcd_DrawLineH(x0,y0, x1);
        y0++;
    }
}

//
// 屏幕绘图函数
//
static void calc_maskc(void)
{
    if (_lava_graph_mode == 1)
    {
        _maskc = _DrawType == 0 ? 0x00 : 0xff;
    }
    else if (_lava_graph_mode == 2)
    {
        _maskc = _DrawType == 0 ? _bgcolor : _fgcolor;
        _maskc |= _maskc << 2;
        _maskc |= _maskc << 4;
    }
    else //if (_lava_graph_mode == 4)
    {
        _maskc = _DrawType == 0 ? _bgcolor : _fgcolor;
        _maskc |= _maskc << 4;
    }
}

short GetPointGX(short x, short y)
{
    u8 mask = byte_mask[_lava_graph_mode] >> ((x & and_mask) * _lava_graph_mode);
    return (((u8*)LCD_MEM)[y * LCD_VRAM_WB + (x>>r_shift) + LCD_BUF_ADD] & mask) >> ((and_mask - (x & and_mask)) * _lava_graph_mode);
}

void PointGX(short x, short y, short type)
{
    SetDrawDest(type^DRAW_SCREEN); //和别的作图函数相反
    _DrawType = type&3;
    calc_maskc();
    Lcd_DrawPixel(x, y);
    update_clip(x,y,x,y);
}

void LineGX(s16 x0, s16 y0, s16 x1, s16 y1, s16 type)
{
    SetDrawDest(type^DRAW_SCREEN); //和别的作图函数相反
    _DrawType = type&3;
    calc_maskc();
    if (y0 == y1)
    {
        if (x0 > x1) { s16 t0 = x0; x0 = x1; x1 = t0; }
        Lcd_DrawLineH(x0, y0, x1);
        update_clip(x0,y0,x1,y1);
        return;
    }
    if (x0 == x1)
    {
        if (y0 > y1) { s16 t0 = y0; y0 = y1; y1 = t0; }
        Lcd_DrawLineV(x0, y0, y1);
        update_clip(x0,y0,x1,y1);
        return;
    }
    Lcd_DrawLine(x0,y0, x1,y1);
    //update_clip(x0,y0,x1,y1);
}

void BoxGX(s16 x0, s16 y0, s16 x1, s16 y1, s16 fill, s16 type)
{
    SetDrawDest(type^DRAW_SCREEN); //和别的作图函数相反
    _DrawType = type&3;
    calc_maskc();
    if (fill == 0)
    {
        Lcd_DrawRect(x0,y0,x1,y1);
    }
    else
    {
        Lcd_FillRect(x0,y0,x1,y1);
    }
    //update_clip(x0,y0,x1,y1);
}

static void Lcd_FillCircle(s16 xc, s16 yc, u16 r)
{
    s16 dx, dy;
    s16 d;
    //
    d = 3 - r * 2;
    dy = r;
    for (dx = 0; dx <= dy; dx++)
    {
        Lcd_DrawLineH(xc-dy, yc-dx, xc+dy);
        if (dx != 0)
        {
            Lcd_DrawLineH(xc-dy, yc+dx, xc+dy);
        }
        if (d < 0)
        {
            d += dx*4 + 6;
        }
        else
        {
            if (dx < dy)
            {
                Lcd_DrawLineH(xc-dx, yc-dy, xc+dx);
                Lcd_DrawLineH(xc-dx, yc+dy, xc+dx);
            }
            d += (dx-dy)*4 + 10;
            dy--;
        }
    }
}

static void Lcd_DrawCircle(s16 xc, s16 yc, u16 r)
{
    s16 dx,dy;
    s16 d;
    //
    d = 3 - r*2;
    dy = r;
    for (dx = 0; dx <= dy; dx++)
    {
        Lcd_DrawPixel(xc-dy, yc-dx);
        if (dx != 0 || dy != 0)
        {
            Lcd_DrawPixel(xc+dy, yc-dx);
        }
        if (dx != 0)
        {
            Lcd_DrawPixel(xc-dy, yc+dx);
            Lcd_DrawPixel(xc+dy, yc+dx);
        }
        if (dx < dy)
        {
            Lcd_DrawPixel(xc-dx, yc-dy);
            Lcd_DrawPixel(xc-dx, yc+dy);
            if (dx != 0)
            {
                Lcd_DrawPixel(xc+dx, yc-dy);
                Lcd_DrawPixel(xc+dx, yc+dy);
            }
        }
        if (d < 0)
        {
            d += dx*4 + 6;
        }
        else
        {
            d += (dx-dy)*4 + 10;
            dy--;
        }
    }
}

void CircleGX(s16 x, s16 y, s16 r, s16 fill, s16 type)
{
    SetDrawDest(type^DRAW_SCREEN);
    _DrawType = type&3;
    calc_maskc();
    if (fill == 0)
    {
        //DrawClipEllipse(x, y, r, r, ScrRect, _DrawType); //TI89 API
        Lcd_DrawCircle(x, y, r);
    }
    else
    {
        Lcd_FillCircle(x, y, r);
    }
    update_clip(x - r, y - r, x + r, y + r);
}

static void draw_ellipse_part(s16 xCenter, s16 yCenter, s16 x, s16 y)
{
    Lcd_DrawPixel(xCenter + x, yCenter + y);
    if (x != 0) //修复2异或模式bug, 不重复绘图
    Lcd_DrawPixel(xCenter - x, yCenter + y);
    if (y != 0) //修复2异或模式bug, 不重复绘图
    {
        Lcd_DrawPixel(xCenter + x, yCenter - y);
        if (x != 0) //修复2异或模式bug, 不重复绘图
        Lcd_DrawPixel(xCenter - x, yCenter - y);
    }
}

static void fill_ellipse_part(s16 xCenter, s16 yCenter, s16 x, s16 y)
{
    Lcd_DrawLineH(xCenter - x, yCenter + y, xCenter + x);
    if (y !=0) //修复2异或模式bug, 不重复绘图
    Lcd_DrawLineH(xCenter - x, yCenter - y, xCenter + x);
}

static void Lcd_DrawEllipse(s16 xCenter, s16 yCenter, s16 Rx, s16 Ry)
{
    s16 Rx2, Ry2;
    s16 twoRx2, twoRy2;
    long p;
    s16 x, y;
    long px, py;

    x = 0;
    px = 0;
    Rx2 = Rx * Rx;
    Ry2 = Ry * Ry;
    twoRx2 = Rx2 << 1;
    twoRy2 = Ry2 << 1;
    y = Ry;
    py = twoRx2 * y;
    draw_ellipse_part(xCenter, yCenter, x, y);
    p = Ry2 - Rx2 * Ry + ((Rx2 + 2) >> 2);
    while (px < py)
    {
        x++;
        px = px + twoRy2;
        if (p < 0) p = p + Ry2 + px;
        else
        {
            y--;
            py = py - twoRx2;
            p = p + Ry2 + px - py;
        }
        draw_ellipse_part(xCenter, yCenter, x, y);//修复2异或模式bug
    }
    p = Ry2 * x * x + Ry2 * x + Rx2 * (y - 1) * (y - 1) - Rx2 * Ry2 + ((Ry2 + 2) >> 2);
    while (y-- > 0)
    {
        py = py - twoRx2;
        if (p > 0) p = p + Rx2 - py;
        else
        {
            x++;
            px = px + twoRy2;
            p = p + Rx2 - py + px;
        }
        draw_ellipse_part(xCenter, yCenter, x, y);
    }
}

static void Lcd_FillEllipse(s16 xCenter, s16 yCenter, s16 Rx, s16 Ry)
{
    s16 Rx2, Ry2;
    s16 twoRx2, twoRy2;
    long p;
    s16 x, y;
    long px, py;

    x = 0;
    px = 0;
    Rx2 = Rx * Rx;
    Ry2 = Ry * Ry;
    twoRx2 = Rx2 << 1;
    twoRy2 = Ry2 << 1;
    y = Ry;
    py = twoRx2 * y;
    fill_ellipse_part(xCenter, yCenter, x, y);
    p = Ry2 - Rx2 * Ry + ((Rx2 + 2) >> 2);
    while (px < py)
    {
        x++;
        px = px + twoRy2;
        if (p < 0) p = p + Ry2 + px;
        else
        {
            y--;
            py = py - twoRx2;
            p = p + Ry2 + px - py;
            fill_ellipse_part(xCenter, yCenter, x, y);//修复2异或模式bug
        }
    }
    p = Ry2 * x * x + Ry2 * x + Rx2 * (y - 1) * (y - 1) - Rx2 * Ry2 + ((Ry2 + 2) >> 2);
    while (y-- > 0)
    {
        py = py - twoRx2;
        if (p > 0) p = p + Rx2 - py;
        else
        {
            x++;
            px = px + twoRy2;
            p = p + Rx2 - py + px;
        }
        fill_ellipse_part(xCenter, yCenter, x, y);
    }
}

void EllipseGX(s16 x, s16 y, s16 a, s16 b, s16 fill, s16 type)
{
    SetDrawDest(type^DRAW_SCREEN);
    _DrawType = type&3;
    calc_maskc();
    if (fill == 0)
    {
        Lcd_DrawEllipse(x, y, a, b);
    }
    else
    {
        Lcd_FillEllipse(x, y, a, b);
    }
    update_clip(x - a, y - b, x + a, y + b);
}

void Clear_LCD_MEM(void)
{
    u8* addr0;
    int h;
    addr0 = LCD_MEM + LCD_BUF_ADD;
    h = _lcd_h;
    while (h-- > 0)
    {
        memset(addr0, 0, _lcd_wb);
        addr0 += LCD_VRAM_WB;
    }
    //memset(LCD_MEM + LCD_BUF_ADD, 0, LCD_VRAM_WB * _lcd_h - (LCD_X0 >> r_shift));
    need_update_lcd = 1;
    clip_type = 1;
    update_clip(0, 0, _lcd_w - 1, _lcd_h - 1);
}

void Clear_LCD_Real(void)
{
#if _USE_DEVICE_TYPE == 1   //BBK9288
    memset(_HW_GBUF, 0xff, (LCD_REAL_WIDTH >> r_shift) * LCD_REAL_HEIGHT);
#elif _USE_DEVICE_TYPE == 2 //NP9588
    memset(_HW_GBUF, _lava_graph_mode >= 4 ? 0xff : 0x00, (LCD_REAL_WIDTH >> r_shift) * LCD_REAL_HEIGHT);
#else
    memset(_HW_GBUF, 0, (LCD_REAL_WIDTH >> r_shift) * LCD_REAL_HEIGHT);
#endif
}

//
// 缓冲绘图函数
//

#define Clear_LCD_BUF       ClearScreen

void ClearScreen(void)
{
    u8* addr0 ;
    int h;
    addr0 = LCD_BUF + LCD_BUF_ADD;
    h = _lcd_h;
    _DrawType = 0;
    calc_maskc();
    while (h-- > 0)
    {
        memset(addr0, _maskc, _lcd_wb);
        addr0 += LCD_VRAM_WB;
    }
    //memset(LCD_BUF+LCD_BUF_ADD, 0, LCD_VRAM_WB * _lcd_h - (LCD_X0 >> r_shift)); //因为clip的存在也不会覆盖背景图
    clip_type = 0;
    update_clip(0, 0, _lcd_w - 1, _lcd_h - 1);
}


void RectangleGX(short x0, short y0, short x1, short y1, short type)
{
    SetDrawDest((u8)type);
    _DrawType = type&3;
    calc_maskc();
    Lcd_DrawRect(x0, y0, x1, y1);
    update_clip(x0, y0, x1, y1);
}

void BlockGX(short x0, short y0, short x1, short y1, short type)
{
    SetDrawDest((u8)type);
    _DrawType = type&3;
    calc_maskc();
    Lcd_FillRect(x0, y0, x1, y1);
    //update_clip(x0, y0, x1, y1);
}

void GetBlockGX(s16 x0, s16 y0, s16 w, s16 h, s16 type, u8* data)
{
    u8* addr0;
    addr0 = (type&DRAW_SCREEN) ? LCD_MEM : LCD_BUF;
    x0 &= ~7;
    w &= ~7;
    addr0 += y0*LCD_VRAM_WB + (x0>>r_shift) + LCD_BUF_ADD;
    w >>= r_shift;
    while (h-- > 0)
    {
        memcpy(data, addr0, w);
        data += w;
        addr0 += LCD_VRAM_WB;
        /*for(x=0; x<width; x++)
        {
            *data++ = addr0[x];
        }
        addr0 += LCD_VRAM_WB;*/
    }
}

void WriteBlockGX(short x0, short y0, short w, short h, short type, const char* bmp)
{
    u8* addr0;
    WORD_T data;
    u16 mask1, mask2;
    int mx, wb;
    int fx, tx;
    int n;
    SetDrawDest((u8)type);
    if (type & BIT(3))
        type = DRAW_NOT;    //debug:未能完整实现, 无法同时or/and/xor和反向数据
    else
        type  &= 7;
    //
    if (x0 >= _lcd_w || y0 >= _lcd_h)
    {
        return;
    }
    //
    if (x0 >= 0 && (x0 & and_mask) == 0 && (w & and_mask) == 0 && y0 >= 0 && type <= 1)
    {
        update_clip(x0, y0, x0 + w - 1, y0 + h - 1);
        x0 >>= r_shift;
        addr0 = Lcd_Dst + LCD_VRAM_WB*y0 + x0;
        w >>= r_shift;
        wb = x0 + w > _lcd_wb ? _lcd_wb - x0 : w;
        h = y0 + h > _lcd_h ? _lcd_h - y0 : h;
        while (h-- > 0)
        {
            memcpy(addr0, bmp, wb);
            bmp += w;
            addr0 += LCD_VRAM_WB;
        }
        return;
    }
    //
    wb = (u16)(w + and_mask) >> r_shift;
    if (y0 < 0)
    {
        h += y0;
        if (h <= 0) return;
        bmp += (u16)(-y0)*wb;
        y0 = 0;
    }
    if (h > _lcd_h - y0)
    {
        h = _lcd_h - y0;
    }
    //
    tx = (w + x0) & and_mask;
    if (x0 < 0)
    {
        if (w + x0 <= 0) return;
        n = (u16)(-x0) >> r_shift;
        bmp += n;
        n <<= r_shift;
        w -= n;
        x0 += n;
    }
    update_clip(x0, y0, x0 + w - 1, y0 + h - 1);
    addr0 = Lcd_Dst + LCD_VRAM_WB*y0 + (x0 < 0 ? -1 : (x0 >> r_shift));
    //
    mx = (u16)(w - tx) >> r_shift;
    fx = (x0 & and_mask) * _lava_graph_mode;
    if (x0<0 || fx>0) { mx++; }
    mask1 = byte_mask[fx];
    mask2 = byte_mask[tx * _lava_graph_mode];
    //
    n = (u16)(_lcd_w + and_mask - x0) >> r_shift;
    if (w <= and_mask)
    {
        if (w <= tx)
        {
            mask1 |= (u8)~mask2;
            mask2 = 0;
        }
        mx = 0;
    }
    if (mx >= n)
    {
        mx = n;
        mask2 = 0;
    }
    if (type <= DRAW_COPY)
    {
        while (h-- > 0)
        {
            data.Word = READ_BU16(bmp) >> fx;
            if (x0 >= 0)
                addr0[0] = (addr0[0] & mask1) | (data.B.ByteH & (u8)~mask1);
            n = 1;
            while (n < mx)
            {
                addr0[n] = data.B.ByteL;
                data.Word = READ_BU16(bmp+n) >> fx;
                n++;
            }
            if (mask2 != 0)
            {
                addr0[n] = (addr0[n] & ~mask2) | (data.B.ByteL & mask2);
            }
            bmp += wb;
            addr0 += LCD_VRAM_WB;
        }
        return;
    }
    if (type == DRAW_OR)
    {
        while (h-- > 0)
        {
            data.Word = READ_BU16(bmp) >> fx;
            if (x0 >= 0)
                addr0[0] |= (data.B.ByteH & (u8)~mask1);
            n = 1;
            while (n < mx)
            {
                addr0[n] |= data.B.ByteL;
                data.Word = READ_BU16(bmp+n) >> fx;
                n++;
            }
            if (mask2 != 0)
            {
                addr0[n] |= (data.B.ByteL & mask2);
            }
            bmp += wb;
            addr0 += LCD_VRAM_WB;
        }
        return;
    }
    if (type == DRAW_AND)
    {
        while (h-- > 0)
        {
            data.Word = READ_BU16(bmp) >> fx;
            if (x0 >= 0)
                addr0[0] &= (data.B.ByteH /*& (u8)~mask1*/ | mask1);
            n = 1;
            while (n < mx)
            {
                addr0[n] &= data.B.ByteL;
                data.Word = READ_BU16(bmp+n) >> fx;
                n++;
            }
            if (mask2 != 0)
            {
                addr0[n] &= ((data.B.ByteL & mask2) | ~mask2);
            }
            bmp += wb;
            addr0 += LCD_VRAM_WB;
        }
        return;
    }
    if (type == DRAW_XOR)
    {
        while (h-- > 0)
        {
            data.Word = READ_BU16(bmp) >> fx;
            if (x0 >= 0)
                addr0[0] ^= (data.B.ByteH & (u8)~mask1);
            n = 1;
            while (n < mx)
            {
                addr0[n] ^= data.B.ByteL;
                data.Word = READ_BU16(bmp+n) >> fx;
                n++;
            }
            if (mask2 != 0)
            {
                addr0[n] ^= (data.B.ByteL & mask2);
            }
            bmp += wb;
            addr0 += LCD_VRAM_WB;
        }
        return;
    }
    if (type == DRAW_NOT)
    {
        while (h-- > 0)
        {
            data.Word = ((u16)~READ_BU16(bmp)) >> fx;
            if (x0 >= 0)
                addr0[0] = (addr0[0] & mask1) | (data.B.ByteH & (u8)~mask1);
            n = 1;
            while (n < mx)
            {
                addr0[n] = data.B.ByteL;
                data.Word = ((u16)~READ_BU16(bmp+n)) >> fx;
                n++;
            }
            if (mask2 != 0)
            {
                addr0[n] = (addr0[n] & ~mask2) | (data.B.ByteL & mask2);
            }
            bmp += wb;
            addr0 += LCD_VRAM_WB;
        }
        return;
    }
    //lava_exit(0);//捕捉到错误的模式后退出
}

#if USE_GRAY_MODE != 0
static void draw_font(short x, short y, short fw, short fh, short type, const char* src)
{
    u8 bmp[16/2*16]; //debug:256色模式为[16*16]
    u8* dst = bmp;
    u8 bx, by, bn = 0;
    u8 mask = 0x80;
    u8 rw = (fw + and_mask) & ~and_mask;
    u8 bc = _bgcolor;
    u8 fc = _fgcolor;
    if (type & BIT(3))
    {
        type &= ~BIT(3);
        bc = _fgcolor;
        fc = _bgcolor;
    }
    for (by = 0; by < fh; by++)
    {
        if (mask != 0x80)
        {
            mask = 0x80;
            src++;
        }
        bn = 0;
        for (bx = 0; bx < rw; bx++)
        {
            *dst <<= _lava_graph_mode;
            *dst |= (*src & mask) ? fc : bc;
            mask >>= 1;
            if (mask == 0)
            {
                mask = 0x80;
                src++;
            }
            bn += _lava_graph_mode;
            if ((bn & 7) == 0)
            {
                dst++;
            }
        }
    }
    WriteBlock(x, y, fw, fh, type, bmp);
}
#endif

#if _USE_FONT12_TYPE == 0
typedef struct
{
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD          bmiColors[1];
    u32 _1;
    u32 gbuf[32 / 8 * 16 / 4];
} BITMAPINFO_32x16;

void font_buf_read(u16* buf, u8 font, u8* chs)
{
    static MDC dc;
    static BITMAPINFO_32x16 bmp;
    char fw, fh, i;
    if (dc.dcBitMapInfo == NULL)
    {
        BITMAPINFO* bp = GraphGetBitMapInfo(NULL);
        memcpy(&bmp, bp, sizeof(BITMAPINFO));
        bmp.bmiHeader.biWidth = 32; //设小了没用, biWidth只能32位对齐
        bmp.bmiHeader.biHeight = 16;
        //
        dc.dcX = 0;
        dc.dcY = 0;
        dc.dcWidth = bmp.bmiHeader.biWidth;
        dc.dcHeight = bmp.bmiHeader.biHeight;
        dc.dcFontID = SYSFONT_GBK12;
        //dc.dcFontStyle = SYSFONT_RMTYPE;
        dc.dcTextColor = 0xffffffff;
        dc.dcBKColor = 0x00000000;
        dc.dcBitMapInfo = (BITMAPINFO*)&bmp;    
    }
    if (font == 12)
    {
        fw = 6;
        fh = 12;
        dc.dcFontID = SYSFONT_GBK12;
    }
    else if (font == 16)
    {
        fw = 8;
        fh = 16;
        dc.dcFontID = SYSFONT_GBK16;
    }
    else
    {// 不支持24号字体, 需要较大改动
        return;
    }
    if (chs[0] & 0x80)
    {
        _cpu_1x();
        GraphDrawText(&dc, 0, 0, fw * 2, fh, 0, chs);
        _cpu_2x();
        for (i = 0; i < fh; i++)
        {
            buf[i] = bmp.gbuf[i];
        }
    }
    else
    {
        _cpu_1x();
        GraphDrawText(&dc, 0, 0, fw, fh, 0, chs);
        _cpu_2x();
        for (i = 0; i < fh; i++)
        {
            ((u8*)buf)[i] = bmp.gbuf[i];
        }
    }
}
#endif

void lava_TextOut(short x, short y, const char* str, short type)
{
    FILE *fp;
    short num, x0;
    u32 pos;
    u16* buf;
    u16 _buf[16];
    u8 fw, fh, buf_add;
    //
    char chs[3];
    u8 font_bs;
    u32 font_eng_base;
    chs[2] = 0;
    //
    #if _USE_CHS_FONT8 == 1
    if (type & DRAW_FONT_L)
    {//debug, 临时增加8号点阵
        TextOut_chs8(x, y, str, type);
        return;
    }
    #endif
    #if _USE_CHS_FONT10 == 1
    if (type & DRAW_FONT_L)
    {//debug, 临时增加8号点阵
        TextOut_chs10(x, y, str, type);
        return;
    }
    #endif
    if (type & DRAW_FONT_L)
    {
        fw = 8; fh = 16;
        _buf[0] = 0; _buf[1] = 0; _buf[14] = 0; _buf[15] = 0;
    #ifdef  _USE_FONT16_TYPE
        buf = &_buf[0];
        buf_add = 0;
    #else
        buf = &_buf[2];
        buf_add = (long)_font12_fp == -1 ? 0 : 2;   //用12号当16号字体绘制英文时的偏移, 但使用名人内部API(-1)时有大字体, 所以偏移为0
    #endif
        font_eng_base = 7614 * 32;
    }
    else
    {
        fw = 6; fh = 12;
        buf = &_buf[0];
        buf_add = 0;
        font_eng_base = 7614 * 22;
    }
    SetDrawDest((u8)type);
    /*if ((type & BIT(3)) || (type & 7)==2)
    {// NOT模式
        _DrawType = 1;
        Lcd_FillRect(x, y, x+6*strlen(str)-1, y+11);
        type = _DrawType = (type & ~7) | 5;//XOR
    }*/
    x0 = is_printf ? 0 : x;
    for (;;)
    {
        num = 0;
        chs[0] = *str++;
        if (chs[0] == 0) break;
        if (!is_printf && _USE_AUTOWRAP == 0)
        {
            if (x >= _lcd_w) break;
        }
        else
        {
            if (chs[0] == '\r')
            {
                continue;
            }
            if (chs[0] == '\n')
            {
                x = x0;
                y += fh;
                continue;
            }
            if (x + fw * ((chs[0] & 0x80) ? 2 : 1) - 1 >= _lcd_w)
            {
                x = x0;
                y += fh;
            }
            if (y >= _lcd_h / fh * fh)
            {
                int h;
                u8* dst = LCD_MEM + LCD_BUF_ADD;
                for (h = fh; h < _lcd_h; h++)
                {
                    memcpy(dst, dst + _lcd_wb * fh, _lcd_wb);
                    dst += _lcd_wb;
                }
                for (h = 0; h < fh; h++)
                {
                    memset(dst, 0, _lcd_wb);
                    dst += _lcd_wb;
                }
                y = _lcd_h / fh * fh - fh;
                update_clip(0, 0, _lcd_w - 1, _lcd_h - 1);
            }
        }
        if (chs[0] & 0x80)
        {// 中文字体
            chs[1] = *str++;
            pos = (chs[0] - (chs[0] >= 0xB0 ? 0xA7 : 0xA1)) * 0x5E + chs[1] - 0xA1;
            //pos = 53 * 0x5E + 0x89;
            /*while (pos >= 61424/22)
            {
                pos -= 61424/22;
                num++;
            }
            pos *= 22;
            fp = (num > 2 || (num == 2 && pos >= 44660)) ? NULL : _font12_fp[num];*/

        #ifdef _USE_FONT16_TYPE
            if (type & DRAW_FONT_L)
            {
                font_bs = 32;
                pos *= font_bs;
                fp = _font16_fp;
            }
            else
        #endif
            {
                font_bs = 22;
                pos *= font_bs;
                fp = _font12_fp;
            }
            if (fp != NULL && pos < font_eng_base/*167508*/)//debug:
            {
                if ((long)fp != -1)
                {
                    buf[11] = 0x0000;
                    font_seek(fp, pos, SEEK_SET);
                    font_read(buf, 1, font_bs, fp);
                }
            #if _USE_FONT12_TYPE == 0
                else
                {
                    font_buf_read(_buf, fh, chs);
                }
            #endif
                (
            #if USE_GRAY_MODE != 0
                _lava_graph_mode != 1 ?
                draw_font :
            #endif
                WriteBlock)(x, y, fh, fh, type, (u8*)_buf);
                x += fw * 2;
                continue;
            }
            chs[0] = '?';
            num = 2;
        }
        //if (chs[0] != 0x00)
        {// 英文字体
            chs[1] = 0;
            //fp = _font12_fp[2];//debug
        #ifdef  _USE_FONT16_TYPE
            if (type & DRAW_FONT_L)
            {
                font_bs = 16;
                fp = _font16_fp;
            }
            else
        #endif
            {
                font_bs = 12;
                fp = _font12_fp;
            }
            do
            {
                if (fp != NULL)
                {
                    if (chs[0] < 32) chs[0] = 32;
                    if ((long)fp != -1)
                    {
                        buf[6] = 0x0000; //buf[7] = 0x0000;
                        //pos = 44660 + (chs[0] - 32) * 12;//debug
                        pos = font_eng_base/*167508*/ + (chs[0] - 32) * font_bs;//debug
                        font_seek(fp, pos, SEEK_SET);
                        font_read(buf, 1, font_bs, fp);
                    }
                #if _USE_FONT12_TYPE == 0
                    else
                    {
                        font_buf_read(_buf, fh, chs);
                    }
                #endif
                    (
                #if USE_GRAY_MODE != 0
                    _lava_graph_mode != 1 ?
                    draw_font :
                #endif
                    WriteBlock)(x, y, fw, fh, type, (u8*)_buf + buf_add);
                    x += fw;
                }
            } while (--num > 0);
        }
    }
    if (is_printf)
    {
        locate_y = y;
        locate_x = x;
    }
}

void XDrawGX(short mode)
{
    int n, h, wb;
    u8* buf;
    u8* buf2;
    u8 mask, mask2, mask_shift, n_shift;
    //long size;
    //WORD_T data;
    update_clip(0, 0, _lcd_w - 1, _lcd_h - 1);
    buf = LCD_BUF + LCD_BUF_ADD;
    wb = _lcd_w >> r_shift;
    // 左移
    if (mode == 0)
    {
        n_shift = _lava_graph_mode;         //   1,    2,    4
        mask_shift = 8 - _lava_graph_mode;  //   7,    6,    4
        mask = byte_mask[_lava_graph_mode]; //0x80, 0xC0, 0xF0
        mask2= byte_mask[mask_shift];       //0xFE, 0xFC, 0xF0
        for (h = 0; h < _lcd_h; h++)
        {
            for (n = 0; n < wb; n += 4)
            {
                WORD32_T t;
                GET_BU32(t, buf);
                t.Word32 <<= n_shift;
                GET_BU32((*(WORD32_T*)buf), &t);
                buf[3] |= (buf[4] & mask) >> mask_shift;
                buf += 4;
            }
            *(buf - 1) &= mask2;
            buf += LCD_VRAM_WB - wb;
        }
        return;
    }
    // 右移
    if (mode == 1)
    {
        n_shift = _lava_graph_mode;         //   1,    2,    4
        mask_shift = 8 - _lava_graph_mode;  //   7,    6,    4
        mask = ~byte_mask[mask_shift];      //0x01, 0x03, 0x0F
        mask2= ~byte_mask[_lava_graph_mode];//0x7F, 0x63, 0x0F
        buf += wb - 4;
        for (h = 0; h < _lcd_h; h++)
        {
            for (n = 0; n < wb; n += 4)
            {
                WORD32_T t;
                GET_BU32(t, buf);
                t.Word32 >>= n_shift;
                GET_BU32((*(WORD32_T*)buf), &t);
                buf[0] |= (buf[-1] & mask) << mask_shift;
                buf -= 4;
            }
            *(buf + 4) &= mask2;
            buf += LCD_VRAM_WB + wb;
        }
        return;
    }
    // 上移
    if (mode == 2)
    {
        h = _lcd_h - 1;
        while (--h >= 0)
        {
            for (n = 0; n < wb; n++)
            {
                *buf++ = *(buf + LCD_VRAM_WB);
            }
            buf += LCD_VRAM_WB - wb;
        }
        for (n = 0; n < wb; n++)
        {
            *buf++ = 0;
        }
        return;
    }
    // 下移
    if (mode == 3)
    {
        buf += LCD_VRAM_WB * (_lcd_h - 1);
        h = _lcd_h - 1;
        while (--h >= 0)
        {
            for (n = 0; n < wb; n++)
            {
                *buf++ = *(buf - LCD_VRAM_WB);
            }
            buf -= LCD_VRAM_WB + wb;
        }
        for (n = 0; n < wb; n++)
        {
            *buf++ = 0;
        }
        return;
    }
    // 左右反转
    if (mode == 4 && _lava_graph_mode == 1)
    {
        #define _RBIT4(n)   (u8)((n&1) << 3 | (n&2) << 1 | (n&4) >> 1 | (n&8) >> 3)
        static const u8 rev4bit[] =
        {
            _RBIT4(0), _RBIT4(1), _RBIT4(2), _RBIT4(3),
            _RBIT4(4), _RBIT4(5), _RBIT4(6), _RBIT4(7),
            _RBIT4(8), _RBIT4(9), _RBIT4(10), _RBIT4(11),
            _RBIT4(12), _RBIT4(13), _RBIT4(14), _RBIT4(15)
        };
        buf2 = buf + wb - 1;
        for (h = 0; h < _lcd_h; h++)
        {
            for (n = 0; n < wb; n += 2)
            {
                u8 t1 = *buf;
                u8 t2 = *buf2;
                *buf++ = rev4bit[t2 & 15] << 4 | rev4bit[t2 >> 4];
                *buf2-- = rev4bit[t1 & 15] << 4 | rev4bit[t1 >> 4];
            }
            buf += LCD_VRAM_WB - (wb >> 1);
            buf2 += LCD_VRAM_WB + (wb >> 1);
        }
        return;
    }
    // 上下反转
    if (mode == 5)
    {
        buf2 = buf + LCD_VRAM_WB * (_lcd_h - 1);
        for (h = 0; h < _lcd_h; h += 2)
        {
            for (n = 0; n < wb; n++)
            {
                u8 t = *buf;
                *buf++ = *buf2;
                *buf2++ = t;
            }
            buf += LCD_VRAM_WB - wb;
            buf2 -= LCD_VRAM_WB + wb;
        }
        return;
    }
    // 屏幕->屏缓
    if (mode == 6)
    {
        buf2 = LCD_MEM + LCD_BUF_ADD;
        for (h = 0; h < _lcd_h; h += 2)
        {
            for (n = 0; n < wb; n++)
            {
                *buf++ = *buf2++;
            }
            buf += LCD_VRAM_WB - wb;
            buf2 += LCD_VRAM_WB - wb;
        }
    }
}

#define _FIX(n)     (n)

#if LCD_REAL_WIDTH == 240 && LCD_REAL_HEIGHT == 160
#if _USE_DEVICE_TYPE == 1
#undef  _FIX
#define _FIX(n)     ((u32)~(n) & 0xffffff)
#endif
const u32 table1x5_g1[256] =
{
    _FIX(0x000000), _FIX(0x070000), _FIX(0x340000), _FIX(0x3f0000), _FIX(0xc00100), _FIX(0xc70100), _FIX(0xf40100), _FIX(0xff0100),
    _FIX(0x000d00), _FIX(0x070d00), _FIX(0x340d00), _FIX(0x3f0d00), _FIX(0xc00f00), _FIX(0xc70f00), _FIX(0xf40f00), _FIX(0xff0f00),
    _FIX(0x007000), _FIX(0x077000), _FIX(0x347000), _FIX(0x3f7000), _FIX(0xc07100), _FIX(0xc77100), _FIX(0xf47100), _FIX(0xff7100),
    _FIX(0x007d00), _FIX(0x077d00), _FIX(0x347d00), _FIX(0x3f7d00), _FIX(0xc07f00), _FIX(0xc77f00), _FIX(0xf47f00), _FIX(0xff7f00),
    _FIX(0x004003), _FIX(0x074003), _FIX(0x344003), _FIX(0x3f4003), _FIX(0xc04103), _FIX(0xc74103), _FIX(0xf44103), _FIX(0xff4103),
    _FIX(0x004d03), _FIX(0x074d03), _FIX(0x344d03), _FIX(0x3f4d03), _FIX(0xc04f03), _FIX(0xc74f03), _FIX(0xf44f03), _FIX(0xff4f03),
    _FIX(0x00f003), _FIX(0x07f003), _FIX(0x34f003), _FIX(0x3ff003), _FIX(0xc0f103), _FIX(0xc7f103), _FIX(0xf4f103), _FIX(0xfff103),
    _FIX(0x00fd03), _FIX(0x07fd03), _FIX(0x34fd03), _FIX(0x3ffd03), _FIX(0xc0ff03), _FIX(0xc7ff03), _FIX(0xf4ff03), _FIX(0xffff03),
    _FIX(0x00001c), _FIX(0x07001c), _FIX(0x34001c), _FIX(0x3f001c), _FIX(0xc0011c), _FIX(0xc7011c), _FIX(0xf4011c), _FIX(0xff011c),
    _FIX(0x000d1c), _FIX(0x070d1c), _FIX(0x340d1c), _FIX(0x3f0d1c), _FIX(0xc00f1c), _FIX(0xc70f1c), _FIX(0xf40f1c), _FIX(0xff0f1c),
    _FIX(0x00701c), _FIX(0x07701c), _FIX(0x34701c), _FIX(0x3f701c), _FIX(0xc0711c), _FIX(0xc7711c), _FIX(0xf4711c), _FIX(0xff711c),
    _FIX(0x007d1c), _FIX(0x077d1c), _FIX(0x347d1c), _FIX(0x3f7d1c), _FIX(0xc07f1c), _FIX(0xc77f1c), _FIX(0xf47f1c), _FIX(0xff7f1c),
    _FIX(0x00401f), _FIX(0x07401f), _FIX(0x34401f), _FIX(0x3f401f), _FIX(0xc0411f), _FIX(0xc7411f), _FIX(0xf4411f), _FIX(0xff411f),
    _FIX(0x004d1f), _FIX(0x074d1f), _FIX(0x344d1f), _FIX(0x3f4d1f), _FIX(0xc04f1f), _FIX(0xc74f1f), _FIX(0xf44f1f), _FIX(0xff4f1f),
    _FIX(0x00f01f), _FIX(0x07f01f), _FIX(0x34f01f), _FIX(0x3ff01f), _FIX(0xc0f11f), _FIX(0xc7f11f), _FIX(0xf4f11f), _FIX(0xfff11f),
    _FIX(0x00fd1f), _FIX(0x07fd1f), _FIX(0x34fd1f), _FIX(0x3ffd1f), _FIX(0xc0ff1f), _FIX(0xc7ff1f), _FIX(0xf4ff1f), _FIX(0xffff1f),
    _FIX(0x0000d0), _FIX(0x0700d0), _FIX(0x3400d0), _FIX(0x3f00d0), _FIX(0xc001d0), _FIX(0xc701d0), _FIX(0xf401d0), _FIX(0xff01d0),
    _FIX(0x000dd0), _FIX(0x070dd0), _FIX(0x340dd0), _FIX(0x3f0dd0), _FIX(0xc00fd0), _FIX(0xc70fd0), _FIX(0xf40fd0), _FIX(0xff0fd0),
    _FIX(0x0070d0), _FIX(0x0770d0), _FIX(0x3470d0), _FIX(0x3f70d0), _FIX(0xc071d0), _FIX(0xc771d0), _FIX(0xf471d0), _FIX(0xff71d0),
    _FIX(0x007dd0), _FIX(0x077dd0), _FIX(0x347dd0), _FIX(0x3f7dd0), _FIX(0xc07fd0), _FIX(0xc77fd0), _FIX(0xf47fd0), _FIX(0xff7fd0),
    _FIX(0x0040d3), _FIX(0x0740d3), _FIX(0x3440d3), _FIX(0x3f40d3), _FIX(0xc041d3), _FIX(0xc741d3), _FIX(0xf441d3), _FIX(0xff41d3),
    _FIX(0x004dd3), _FIX(0x074dd3), _FIX(0x344dd3), _FIX(0x3f4dd3), _FIX(0xc04fd3), _FIX(0xc74fd3), _FIX(0xf44fd3), _FIX(0xff4fd3),
    _FIX(0x00f0d3), _FIX(0x07f0d3), _FIX(0x34f0d3), _FIX(0x3ff0d3), _FIX(0xc0f1d3), _FIX(0xc7f1d3), _FIX(0xf4f1d3), _FIX(0xfff1d3),
    _FIX(0x00fdd3), _FIX(0x07fdd3), _FIX(0x34fdd3), _FIX(0x3ffdd3), _FIX(0xc0ffd3), _FIX(0xc7ffd3), _FIX(0xf4ffd3), _FIX(0xffffd3),
    _FIX(0x0000fc), _FIX(0x0700fc), _FIX(0x3400fc), _FIX(0x3f00fc), _FIX(0xc001fc), _FIX(0xc701fc), _FIX(0xf401fc), _FIX(0xff01fc),
    _FIX(0x000dfc), _FIX(0x070dfc), _FIX(0x340dfc), _FIX(0x3f0dfc), _FIX(0xc00ffc), _FIX(0xc70ffc), _FIX(0xf40ffc), _FIX(0xff0ffc),
    _FIX(0x0070fc), _FIX(0x0770fc), _FIX(0x3470fc), _FIX(0x3f70fc), _FIX(0xc071fc), _FIX(0xc771fc), _FIX(0xf471fc), _FIX(0xff71fc),
    _FIX(0x007dfc), _FIX(0x077dfc), _FIX(0x347dfc), _FIX(0x3f7dfc), _FIX(0xc07ffc), _FIX(0xc77ffc), _FIX(0xf47ffc), _FIX(0xff7ffc),
    _FIX(0x0040ff), _FIX(0x0740ff), _FIX(0x3440ff), _FIX(0x3f40ff), _FIX(0xc041ff), _FIX(0xc741ff), _FIX(0xf441ff), _FIX(0xff41ff),
    _FIX(0x004dff), _FIX(0x074dff), _FIX(0x344dff), _FIX(0x3f4dff), _FIX(0xc04fff), _FIX(0xc74fff), _FIX(0xf44fff), _FIX(0xff4fff),
    _FIX(0x00f0ff), _FIX(0x07f0ff), _FIX(0x34f0ff), _FIX(0x3ff0ff), _FIX(0xc0f1ff), _FIX(0xc7f1ff), _FIX(0xf4f1ff), _FIX(0xfff1ff),
    _FIX(0x00fdff), _FIX(0x07fdff), _FIX(0x34fdff), _FIX(0x3ffdff), _FIX(0xc0ffff), _FIX(0xc7ffff), _FIX(0xf4ffff), _FIX(0xffffff),
};

const u32 table1x5_g1_bold[256] =
{
    _FIX(0x000000), _FIX(0x0f0000), _FIX(0x3c0000), _FIX(0x3f0000), _FIX(0xc00300), _FIX(0xcf0300), _FIX(0xfc0300), _FIX(0xff0300),
    _FIX(0x000f00), _FIX(0x0f0f00), _FIX(0x3c0f00), _FIX(0x3f0f00), _FIX(0xc00f00), _FIX(0xcf0f00), _FIX(0xfc0f00), _FIX(0xff0f00),
    _FIX(0x00f000), _FIX(0x0ff000), _FIX(0x3cf000), _FIX(0x3ff000), _FIX(0xc0f300), _FIX(0xcff300), _FIX(0xfcf300), _FIX(0xfff300),
    _FIX(0x00ff00), _FIX(0x0fff00), _FIX(0x3cff00), _FIX(0x3fff00), _FIX(0xc0ff00), _FIX(0xcfff00), _FIX(0xfcff00), _FIX(0xffff00),
    _FIX(0x00c003), _FIX(0x0fc003), _FIX(0x3cc003), _FIX(0x3fc003), _FIX(0xc0c303), _FIX(0xcfc303), _FIX(0xfcc303), _FIX(0xffc303),
    _FIX(0x00cf03), _FIX(0x0fcf03), _FIX(0x3ccf03), _FIX(0x3fcf03), _FIX(0xc0cf03), _FIX(0xcfcf03), _FIX(0xfccf03), _FIX(0xffcf03),
    _FIX(0x00f003), _FIX(0x0ff003), _FIX(0x3cf003), _FIX(0x3ff003), _FIX(0xc0f303), _FIX(0xcff303), _FIX(0xfcf303), _FIX(0xfff303),
    _FIX(0x00ff03), _FIX(0x0fff03), _FIX(0x3cff03), _FIX(0x3fff03), _FIX(0xc0ff03), _FIX(0xcfff03), _FIX(0xfcff03), _FIX(0xffff03),
    _FIX(0x00003c), _FIX(0x0f003c), _FIX(0x3c003c), _FIX(0x3f003c), _FIX(0xc0033c), _FIX(0xcf033c), _FIX(0xfc033c), _FIX(0xff033c),
    _FIX(0x000f3c), _FIX(0x0f0f3c), _FIX(0x3c0f3c), _FIX(0x3f0f3c), _FIX(0xc00f3c), _FIX(0xcf0f3c), _FIX(0xfc0f3c), _FIX(0xff0f3c),
    _FIX(0x00f03c), _FIX(0x0ff03c), _FIX(0x3cf03c), _FIX(0x3ff03c), _FIX(0xc0f33c), _FIX(0xcff33c), _FIX(0xfcf33c), _FIX(0xfff33c),
    _FIX(0x00ff3c), _FIX(0x0fff3c), _FIX(0x3cff3c), _FIX(0x3fff3c), _FIX(0xc0ff3c), _FIX(0xcfff3c), _FIX(0xfcff3c), _FIX(0xffff3c),
    _FIX(0x00c03f), _FIX(0x0fc03f), _FIX(0x3cc03f), _FIX(0x3fc03f), _FIX(0xc0c33f), _FIX(0xcfc33f), _FIX(0xfcc33f), _FIX(0xffc33f),
    _FIX(0x00cf3f), _FIX(0x0fcf3f), _FIX(0x3ccf3f), _FIX(0x3fcf3f), _FIX(0xc0cf3f), _FIX(0xcfcf3f), _FIX(0xfccf3f), _FIX(0xffcf3f),
    _FIX(0x00f03f), _FIX(0x0ff03f), _FIX(0x3cf03f), _FIX(0x3ff03f), _FIX(0xc0f33f), _FIX(0xcff33f), _FIX(0xfcf33f), _FIX(0xfff33f),
    _FIX(0x00ff3f), _FIX(0x0fff3f), _FIX(0x3cff3f), _FIX(0x3fff3f), _FIX(0xc0ff3f), _FIX(0xcfff3f), _FIX(0xfcff3f), _FIX(0xffff3f),
    _FIX(0x0000f0), _FIX(0x0f00f0), _FIX(0x3c00f0), _FIX(0x3f00f0), _FIX(0xc003f0), _FIX(0xcf03f0), _FIX(0xfc03f0), _FIX(0xff03f0),
    _FIX(0x000ff0), _FIX(0x0f0ff0), _FIX(0x3c0ff0), _FIX(0x3f0ff0), _FIX(0xc00ff0), _FIX(0xcf0ff0), _FIX(0xfc0ff0), _FIX(0xff0ff0),
    _FIX(0x00f0f0), _FIX(0x0ff0f0), _FIX(0x3cf0f0), _FIX(0x3ff0f0), _FIX(0xc0f3f0), _FIX(0xcff3f0), _FIX(0xfcf3f0), _FIX(0xfff3f0),
    _FIX(0x00fff0), _FIX(0x0ffff0), _FIX(0x3cfff0), _FIX(0x3ffff0), _FIX(0xc0fff0), _FIX(0xcffff0), _FIX(0xfcfff0), _FIX(0xfffff0),
    _FIX(0x00c0f3), _FIX(0x0fc0f3), _FIX(0x3cc0f3), _FIX(0x3fc0f3), _FIX(0xc0c3f3), _FIX(0xcfc3f3), _FIX(0xfcc3f3), _FIX(0xffc3f3),
    _FIX(0x00cff3), _FIX(0x0fcff3), _FIX(0x3ccff3), _FIX(0x3fcff3), _FIX(0xc0cff3), _FIX(0xcfcff3), _FIX(0xfccff3), _FIX(0xffcff3),
    _FIX(0x00f0f3), _FIX(0x0ff0f3), _FIX(0x3cf0f3), _FIX(0x3ff0f3), _FIX(0xc0f3f3), _FIX(0xcff3f3), _FIX(0xfcf3f3), _FIX(0xfff3f3),
    _FIX(0x00fff3), _FIX(0x0ffff3), _FIX(0x3cfff3), _FIX(0x3ffff3), _FIX(0xc0fff3), _FIX(0xcffff3), _FIX(0xfcfff3), _FIX(0xfffff3),
    _FIX(0x0000fc), _FIX(0x0f00fc), _FIX(0x3c00fc), _FIX(0x3f00fc), _FIX(0xc003fc), _FIX(0xcf03fc), _FIX(0xfc03fc), _FIX(0xff03fc),
    _FIX(0x000ffc), _FIX(0x0f0ffc), _FIX(0x3c0ffc), _FIX(0x3f0ffc), _FIX(0xc00ffc), _FIX(0xcf0ffc), _FIX(0xfc0ffc), _FIX(0xff0ffc),
    _FIX(0x00f0fc), _FIX(0x0ff0fc), _FIX(0x3cf0fc), _FIX(0x3ff0fc), _FIX(0xc0f3fc), _FIX(0xcff3fc), _FIX(0xfcf3fc), _FIX(0xfff3fc),
    _FIX(0x00fffc), _FIX(0x0ffffc), _FIX(0x3cfffc), _FIX(0x3ffffc), _FIX(0xc0fffc), _FIX(0xcffffc), _FIX(0xfcfffc), _FIX(0xfffffc),
    _FIX(0x00c0ff), _FIX(0x0fc0ff), _FIX(0x3cc0ff), _FIX(0x3fc0ff), _FIX(0xc0c3ff), _FIX(0xcfc3ff), _FIX(0xfcc3ff), _FIX(0xffc3ff),
    _FIX(0x00cfff), _FIX(0x0fcfff), _FIX(0x3ccfff), _FIX(0x3fcfff), _FIX(0xc0cfff), _FIX(0xcfcfff), _FIX(0xfccfff), _FIX(0xffcfff),
    _FIX(0x00f0ff), _FIX(0x0ff0ff), _FIX(0x3cf0ff), _FIX(0x3ff0ff), _FIX(0xc0f3ff), _FIX(0xcff3ff), _FIX(0xfcf3ff), _FIX(0xfff3ff),
    _FIX(0x00ffff), _FIX(0x0fffff), _FIX(0x3cffff), _FIX(0x3fffff), _FIX(0xc0ffff), _FIX(0xcfffff), _FIX(0xfcffff), _FIX(0xffffff),
};


#if _USE_DEVICE_TYPE == 1
#undef  _FIX
#define _FIX(n)     (u16)((n) ^ 0xf0ff)
#endif
const u16 table1x5_g2_a[256] =
{
    _FIX(0x0000), _FIX(0x1000), _FIX(0x6000), _FIX(0x7000), _FIX(0x0001), _FIX(0x5001), _FIX(0x6001), _FIX(0xb001),
    _FIX(0x4002), _FIX(0x5002), _FIX(0xa002), _FIX(0xb002), _FIX(0x4003), _FIX(0x9003), _FIX(0xa003), _FIX(0xf003),
    _FIX(0x0004), _FIX(0x1004), _FIX(0x6004), _FIX(0x7004), _FIX(0x0005), _FIX(0x5005), _FIX(0x6005), _FIX(0xb005),
    _FIX(0x4006), _FIX(0x5006), _FIX(0xa006), _FIX(0xb006), _FIX(0x4007), _FIX(0x9007), _FIX(0xa007), _FIX(0xf007),
    _FIX(0x0018), _FIX(0x1018), _FIX(0x6018), _FIX(0x7018), _FIX(0x0019), _FIX(0x5019), _FIX(0x6019), _FIX(0xb019),
    _FIX(0x401a), _FIX(0x501a), _FIX(0xa01a), _FIX(0xb01a), _FIX(0x401b), _FIX(0x901b), _FIX(0xa01b), _FIX(0xf01b),
    _FIX(0x001c), _FIX(0x101c), _FIX(0x601c), _FIX(0x701c), _FIX(0x001d), _FIX(0x501d), _FIX(0x601d), _FIX(0xb01d),
    _FIX(0x401e), _FIX(0x501e), _FIX(0xa01e), _FIX(0xb01e), _FIX(0x401f), _FIX(0x901f), _FIX(0xa01f), _FIX(0xf01f),
    _FIX(0x0040), _FIX(0x1040), _FIX(0x6040), _FIX(0x7040), _FIX(0x0041), _FIX(0x5041), _FIX(0x6041), _FIX(0xb041),
    _FIX(0x4042), _FIX(0x5042), _FIX(0xa042), _FIX(0xb042), _FIX(0x4043), _FIX(0x9043), _FIX(0xa043), _FIX(0xf043),
    _FIX(0x0054), _FIX(0x1054), _FIX(0x6054), _FIX(0x7054), _FIX(0x0055), _FIX(0x5055), _FIX(0x6055), _FIX(0xb055),
    _FIX(0x4056), _FIX(0x5056), _FIX(0xa056), _FIX(0xb056), _FIX(0x4057), _FIX(0x9057), _FIX(0xa057), _FIX(0xf057),
    _FIX(0x0058), _FIX(0x1058), _FIX(0x6058), _FIX(0x7058), _FIX(0x0059), _FIX(0x5059), _FIX(0x6059), _FIX(0xb059),
    _FIX(0x405a), _FIX(0x505a), _FIX(0xa05a), _FIX(0xb05a), _FIX(0x405b), _FIX(0x905b), _FIX(0xa05b), _FIX(0xf05b),
    _FIX(0x006c), _FIX(0x106c), _FIX(0x606c), _FIX(0x706c), _FIX(0x006d), _FIX(0x506d), _FIX(0x606d), _FIX(0xb06d),
    _FIX(0x406e), _FIX(0x506e), _FIX(0xa06e), _FIX(0xb06e), _FIX(0x406f), _FIX(0x906f), _FIX(0xa06f), _FIX(0xf06f),
    _FIX(0x0090), _FIX(0x1090), _FIX(0x6090), _FIX(0x7090), _FIX(0x0091), _FIX(0x5091), _FIX(0x6091), _FIX(0xb091),
    _FIX(0x4092), _FIX(0x5092), _FIX(0xa092), _FIX(0xb092), _FIX(0x4093), _FIX(0x9093), _FIX(0xa093), _FIX(0xf093),
    _FIX(0x0094), _FIX(0x1094), _FIX(0x6094), _FIX(0x7094), _FIX(0x0095), _FIX(0x5095), _FIX(0x6095), _FIX(0xb095),
    _FIX(0x4096), _FIX(0x5096), _FIX(0xa096), _FIX(0xb096), _FIX(0x4097), _FIX(0x9097), _FIX(0xa097), _FIX(0xf097),
    _FIX(0x00a8), _FIX(0x10a8), _FIX(0x60a8), _FIX(0x70a8), _FIX(0x00a9), _FIX(0x50a9), _FIX(0x60a9), _FIX(0xb0a9),
    _FIX(0x40aa), _FIX(0x50aa), _FIX(0xa0aa), _FIX(0xb0aa), _FIX(0x40ab), _FIX(0x90ab), _FIX(0xa0ab), _FIX(0xf0ab),
    _FIX(0x00ac), _FIX(0x10ac), _FIX(0x60ac), _FIX(0x70ac), _FIX(0x00ad), _FIX(0x50ad), _FIX(0x60ad), _FIX(0xb0ad),
    _FIX(0x40ae), _FIX(0x50ae), _FIX(0xa0ae), _FIX(0xb0ae), _FIX(0x40af), _FIX(0x90af), _FIX(0xa0af), _FIX(0xf0af),
    _FIX(0x00d0), _FIX(0x10d0), _FIX(0x60d0), _FIX(0x70d0), _FIX(0x00d1), _FIX(0x50d1), _FIX(0x60d1), _FIX(0xb0d1),
    _FIX(0x40d2), _FIX(0x50d2), _FIX(0xa0d2), _FIX(0xb0d2), _FIX(0x40d3), _FIX(0x90d3), _FIX(0xa0d3), _FIX(0xf0d3),
    _FIX(0x00e4), _FIX(0x10e4), _FIX(0x60e4), _FIX(0x70e4), _FIX(0x00e5), _FIX(0x50e5), _FIX(0x60e5), _FIX(0xb0e5),
    _FIX(0x40e6), _FIX(0x50e6), _FIX(0xa0e6), _FIX(0xb0e6), _FIX(0x40e7), _FIX(0x90e7), _FIX(0xa0e7), _FIX(0xf0e7),
    _FIX(0x00e8), _FIX(0x10e8), _FIX(0x60e8), _FIX(0x70e8), _FIX(0x00e9), _FIX(0x50e9), _FIX(0x60e9), _FIX(0xb0e9),
    _FIX(0x40ea), _FIX(0x50ea), _FIX(0xa0ea), _FIX(0xb0ea), _FIX(0x40eb), _FIX(0x90eb), _FIX(0xa0eb), _FIX(0xf0eb),
    _FIX(0x00fc), _FIX(0x10fc), _FIX(0x60fc), _FIX(0x70fc), _FIX(0x00fd), _FIX(0x50fd), _FIX(0x60fd), _FIX(0xb0fd),
    _FIX(0x40fe), _FIX(0x50fe), _FIX(0xa0fe), _FIX(0xb0fe), _FIX(0x40ff), _FIX(0x90ff), _FIX(0xa0ff), _FIX(0xf0ff),
};

const u16 table1x5_g4_a[256] =
{
    _FIX(0x0000), _FIX(0x1000), _FIX(0x2001), _FIX(0x3001), _FIX(0x4002), _FIX(0x5002), _FIX(0x6003), _FIX(0x7003),
    _FIX(0x8004), _FIX(0x9004), _FIX(0xa005), _FIX(0xb005), _FIX(0xc006), _FIX(0xd006), _FIX(0xe007), _FIX(0xf007),
    _FIX(0x0010), _FIX(0x1011), _FIX(0x2011), _FIX(0x3012), _FIX(0x4012), _FIX(0x5013), _FIX(0x6013), _FIX(0x7014),
    _FIX(0x8014), _FIX(0x9015), _FIX(0xa015), _FIX(0xb016), _FIX(0xc016), _FIX(0xd017), _FIX(0xe017), _FIX(0xf018),
    _FIX(0x0021), _FIX(0x1021), _FIX(0x2022), _FIX(0x3022), _FIX(0x4023), _FIX(0x5023), _FIX(0x6024), _FIX(0x7024),
    _FIX(0x8025), _FIX(0x9025), _FIX(0xa026), _FIX(0xb026), _FIX(0xc027), _FIX(0xd027), _FIX(0xe028), _FIX(0xf028),
    _FIX(0x0031), _FIX(0x1032), _FIX(0x2032), _FIX(0x3033), _FIX(0x4033), _FIX(0x5034), _FIX(0x6034), _FIX(0x7035),
    _FIX(0x8035), _FIX(0x9036), _FIX(0xa036), _FIX(0xb037), _FIX(0xc037), _FIX(0xd038), _FIX(0xe038), _FIX(0xf039),
    _FIX(0x0042), _FIX(0x1042), _FIX(0x2043), _FIX(0x3043), _FIX(0x4044), _FIX(0x5044), _FIX(0x6045), _FIX(0x7045),
    _FIX(0x8046), _FIX(0x9046), _FIX(0xa047), _FIX(0xb047), _FIX(0xc048), _FIX(0xd048), _FIX(0xe049), _FIX(0xf049),
    _FIX(0x0052), _FIX(0x1053), _FIX(0x2053), _FIX(0x3054), _FIX(0x4054), _FIX(0x5055), _FIX(0x6055), _FIX(0x7056),
    _FIX(0x8056), _FIX(0x9057), _FIX(0xa057), _FIX(0xb058), _FIX(0xc058), _FIX(0xd059), _FIX(0xe059), _FIX(0xf05a),
    _FIX(0x0063), _FIX(0x1063), _FIX(0x2064), _FIX(0x3064), _FIX(0x4065), _FIX(0x5065), _FIX(0x6066), _FIX(0x7066),
    _FIX(0x8067), _FIX(0x9067), _FIX(0xa068), _FIX(0xb068), _FIX(0xc069), _FIX(0xd069), _FIX(0xe06a), _FIX(0xf06a),
    _FIX(0x0073), _FIX(0x1074), _FIX(0x2074), _FIX(0x3075), _FIX(0x4075), _FIX(0x5076), _FIX(0x6076), _FIX(0x7077),
    _FIX(0x8077), _FIX(0x9078), _FIX(0xa078), _FIX(0xb079), _FIX(0xc079), _FIX(0xd07a), _FIX(0xe07a), _FIX(0xf07b),
    _FIX(0x0084), _FIX(0x1084), _FIX(0x2085), _FIX(0x3085), _FIX(0x4086), _FIX(0x5086), _FIX(0x6087), _FIX(0x7087),
    _FIX(0x8088), _FIX(0x9088), _FIX(0xa089), _FIX(0xb089), _FIX(0xc08a), _FIX(0xd08a), _FIX(0xe08b), _FIX(0xf08b),
    _FIX(0x0094), _FIX(0x1095), _FIX(0x2095), _FIX(0x3096), _FIX(0x4096), _FIX(0x5097), _FIX(0x6097), _FIX(0x7098),
    _FIX(0x8098), _FIX(0x9099), _FIX(0xa099), _FIX(0xb09a), _FIX(0xc09a), _FIX(0xd09b), _FIX(0xe09b), _FIX(0xf09c),
    _FIX(0x00a5), _FIX(0x10a5), _FIX(0x20a6), _FIX(0x30a6), _FIX(0x40a7), _FIX(0x50a7), _FIX(0x60a8), _FIX(0x70a8),
    _FIX(0x80a9), _FIX(0x90a9), _FIX(0xa0aa), _FIX(0xb0aa), _FIX(0xc0ab), _FIX(0xd0ab), _FIX(0xe0ac), _FIX(0xf0ac),
    _FIX(0x00b5), _FIX(0x10b6), _FIX(0x20b6), _FIX(0x30b7), _FIX(0x40b7), _FIX(0x50b8), _FIX(0x60b8), _FIX(0x70b9),
    _FIX(0x80b9), _FIX(0x90ba), _FIX(0xa0ba), _FIX(0xb0bb), _FIX(0xc0bb), _FIX(0xd0bc), _FIX(0xe0bc), _FIX(0xf0bd),
    _FIX(0x00c6), _FIX(0x10c6), _FIX(0x20c7), _FIX(0x30c7), _FIX(0x40c8), _FIX(0x50c8), _FIX(0x60c9), _FIX(0x70c9),
    _FIX(0x80ca), _FIX(0x90ca), _FIX(0xa0cb), _FIX(0xb0cb), _FIX(0xc0cc), _FIX(0xd0cc), _FIX(0xe0cd), _FIX(0xf0cd),
    _FIX(0x00d6), _FIX(0x10d7), _FIX(0x20d7), _FIX(0x30d8), _FIX(0x40d8), _FIX(0x50d9), _FIX(0x60d9), _FIX(0x70da),
    _FIX(0x80da), _FIX(0x90db), _FIX(0xa0db), _FIX(0xb0dc), _FIX(0xc0dc), _FIX(0xd0dd), _FIX(0xe0dd), _FIX(0xf0de),
    _FIX(0x00e7), _FIX(0x10e7), _FIX(0x20e8), _FIX(0x30e8), _FIX(0x40e9), _FIX(0x50e9), _FIX(0x60ea), _FIX(0x70ea),
    _FIX(0x80eb), _FIX(0x90eb), _FIX(0xa0ec), _FIX(0xb0ec), _FIX(0xc0ed), _FIX(0xd0ed), _FIX(0xe0ee), _FIX(0xf0ee),
    _FIX(0x00f7), _FIX(0x10f8), _FIX(0x20f8), _FIX(0x30f9), _FIX(0x40f9), _FIX(0x50fa), _FIX(0x60fa), _FIX(0x70fb),
    _FIX(0x80fb), _FIX(0x90fc), _FIX(0xa0fc), _FIX(0xb0fd), _FIX(0xc0fd), _FIX(0xd0fe), _FIX(0xe0fe), _FIX(0xf0ff),
};

#if _USE_DEVICE_TYPE == 1
#undef  _FIX
#define _FIX(n)     (u16)((n) ^ 0xff0f)
#endif
const u16 table1x5_g2_b[256] =
{
    _FIX(0x0000), _FIX(0x0100), _FIX(0x0600), _FIX(0x0700), _FIX(0x1000), _FIX(0x1500), _FIX(0x1600), _FIX(0x1b00),
    _FIX(0x2400), _FIX(0x2500), _FIX(0x2a00), _FIX(0x2b00), _FIX(0x3400), _FIX(0x3900), _FIX(0x3a00), _FIX(0x3f00),
    _FIX(0x4000), _FIX(0x4100), _FIX(0x4600), _FIX(0x4700), _FIX(0x5000), _FIX(0x5500), _FIX(0x5600), _FIX(0x5b00),
    _FIX(0x6400), _FIX(0x6500), _FIX(0x6a00), _FIX(0x6b00), _FIX(0x7400), _FIX(0x7900), _FIX(0x7a00), _FIX(0x7f00),
    _FIX(0x8001), _FIX(0x8101), _FIX(0x8601), _FIX(0x8701), _FIX(0x9001), _FIX(0x9501), _FIX(0x9601), _FIX(0x9b01),
    _FIX(0xa401), _FIX(0xa501), _FIX(0xaa01), _FIX(0xab01), _FIX(0xb401), _FIX(0xb901), _FIX(0xba01), _FIX(0xbf01),
    _FIX(0xc001), _FIX(0xc101), _FIX(0xc601), _FIX(0xc701), _FIX(0xd001), _FIX(0xd501), _FIX(0xd601), _FIX(0xdb01),
    _FIX(0xe401), _FIX(0xe501), _FIX(0xea01), _FIX(0xeb01), _FIX(0xf401), _FIX(0xf901), _FIX(0xfa01), _FIX(0xff01),
    _FIX(0x0004), _FIX(0x0104), _FIX(0x0604), _FIX(0x0704), _FIX(0x1004), _FIX(0x1504), _FIX(0x1604), _FIX(0x1b04),
    _FIX(0x2404), _FIX(0x2504), _FIX(0x2a04), _FIX(0x2b04), _FIX(0x3404), _FIX(0x3904), _FIX(0x3a04), _FIX(0x3f04),
    _FIX(0x4005), _FIX(0x4105), _FIX(0x4605), _FIX(0x4705), _FIX(0x5005), _FIX(0x5505), _FIX(0x5605), _FIX(0x5b05),
    _FIX(0x6405), _FIX(0x6505), _FIX(0x6a05), _FIX(0x6b05), _FIX(0x7405), _FIX(0x7905), _FIX(0x7a05), _FIX(0x7f05),
    _FIX(0x8005), _FIX(0x8105), _FIX(0x8605), _FIX(0x8705), _FIX(0x9005), _FIX(0x9505), _FIX(0x9605), _FIX(0x9b05),
    _FIX(0xa405), _FIX(0xa505), _FIX(0xaa05), _FIX(0xab05), _FIX(0xb405), _FIX(0xb905), _FIX(0xba05), _FIX(0xbf05),
    _FIX(0xc006), _FIX(0xc106), _FIX(0xc606), _FIX(0xc706), _FIX(0xd006), _FIX(0xd506), _FIX(0xd606), _FIX(0xdb06),
    _FIX(0xe406), _FIX(0xe506), _FIX(0xea06), _FIX(0xeb06), _FIX(0xf406), _FIX(0xf906), _FIX(0xfa06), _FIX(0xff06),
    _FIX(0x0009), _FIX(0x0109), _FIX(0x0609), _FIX(0x0709), _FIX(0x1009), _FIX(0x1509), _FIX(0x1609), _FIX(0x1b09),
    _FIX(0x2409), _FIX(0x2509), _FIX(0x2a09), _FIX(0x2b09), _FIX(0x3409), _FIX(0x3909), _FIX(0x3a09), _FIX(0x3f09),
    _FIX(0x4009), _FIX(0x4109), _FIX(0x4609), _FIX(0x4709), _FIX(0x5009), _FIX(0x5509), _FIX(0x5609), _FIX(0x5b09),
    _FIX(0x6409), _FIX(0x6509), _FIX(0x6a09), _FIX(0x6b09), _FIX(0x7409), _FIX(0x7909), _FIX(0x7a09), _FIX(0x7f09),
    _FIX(0x800a), _FIX(0x810a), _FIX(0x860a), _FIX(0x870a), _FIX(0x900a), _FIX(0x950a), _FIX(0x960a), _FIX(0x9b0a),
    _FIX(0xa40a), _FIX(0xa50a), _FIX(0xaa0a), _FIX(0xab0a), _FIX(0xb40a), _FIX(0xb90a), _FIX(0xba0a), _FIX(0xbf0a),
    _FIX(0xc00a), _FIX(0xc10a), _FIX(0xc60a), _FIX(0xc70a), _FIX(0xd00a), _FIX(0xd50a), _FIX(0xd60a), _FIX(0xdb0a),
    _FIX(0xe40a), _FIX(0xe50a), _FIX(0xea0a), _FIX(0xeb0a), _FIX(0xf40a), _FIX(0xf90a), _FIX(0xfa0a), _FIX(0xff0a),
    _FIX(0x000d), _FIX(0x010d), _FIX(0x060d), _FIX(0x070d), _FIX(0x100d), _FIX(0x150d), _FIX(0x160d), _FIX(0x1b0d),
    _FIX(0x240d), _FIX(0x250d), _FIX(0x2a0d), _FIX(0x2b0d), _FIX(0x340d), _FIX(0x390d), _FIX(0x3a0d), _FIX(0x3f0d),
    _FIX(0x400e), _FIX(0x410e), _FIX(0x460e), _FIX(0x470e), _FIX(0x500e), _FIX(0x550e), _FIX(0x560e), _FIX(0x5b0e),
    _FIX(0x640e), _FIX(0x650e), _FIX(0x6a0e), _FIX(0x6b0e), _FIX(0x740e), _FIX(0x790e), _FIX(0x7a0e), _FIX(0x7f0e),
    _FIX(0x800e), _FIX(0x810e), _FIX(0x860e), _FIX(0x870e), _FIX(0x900e), _FIX(0x950e), _FIX(0x960e), _FIX(0x9b0e),
    _FIX(0xa40e), _FIX(0xa50e), _FIX(0xaa0e), _FIX(0xab0e), _FIX(0xb40e), _FIX(0xb90e), _FIX(0xba0e), _FIX(0xbf0e),
    _FIX(0xc00f), _FIX(0xc10f), _FIX(0xc60f), _FIX(0xc70f), _FIX(0xd00f), _FIX(0xd50f), _FIX(0xd60f), _FIX(0xdb0f),
    _FIX(0xe40f), _FIX(0xe50f), _FIX(0xea0f), _FIX(0xeb0f), _FIX(0xf40f), _FIX(0xf90f), _FIX(0xfa0f), _FIX(0xff0f),
};

const u16 table1x5_g4_b[256] =
{
    _FIX(0x0000), _FIX(0x0100), _FIX(0x1200), _FIX(0x1300), _FIX(0x2400), _FIX(0x2500), _FIX(0x3600), _FIX(0x3700),
    _FIX(0x4800), _FIX(0x4900), _FIX(0x5a00), _FIX(0x5b00), _FIX(0x6c00), _FIX(0x6d00), _FIX(0x7e00), _FIX(0x7f00),
    _FIX(0x0001), _FIX(0x1101), _FIX(0x1201), _FIX(0x2301), _FIX(0x2401), _FIX(0x3501), _FIX(0x3601), _FIX(0x4701),
    _FIX(0x4801), _FIX(0x5901), _FIX(0x5a01), _FIX(0x6b01), _FIX(0x6c01), _FIX(0x7d01), _FIX(0x7e01), _FIX(0x8f01),
    _FIX(0x1002), _FIX(0x1102), _FIX(0x2202), _FIX(0x2302), _FIX(0x3402), _FIX(0x3502), _FIX(0x4602), _FIX(0x4702),
    _FIX(0x5802), _FIX(0x5902), _FIX(0x6a02), _FIX(0x6b02), _FIX(0x7c02), _FIX(0x7d02), _FIX(0x8e02), _FIX(0x8f02),
    _FIX(0x1003), _FIX(0x2103), _FIX(0x2203), _FIX(0x3303), _FIX(0x3403), _FIX(0x4503), _FIX(0x4603), _FIX(0x5703),
    _FIX(0x5803), _FIX(0x6903), _FIX(0x6a03), _FIX(0x7b03), _FIX(0x7c03), _FIX(0x8d03), _FIX(0x8e03), _FIX(0x9f03),
    _FIX(0x2004), _FIX(0x2104), _FIX(0x3204), _FIX(0x3304), _FIX(0x4404), _FIX(0x4504), _FIX(0x5604), _FIX(0x5704),
    _FIX(0x6804), _FIX(0x6904), _FIX(0x7a04), _FIX(0x7b04), _FIX(0x8c04), _FIX(0x8d04), _FIX(0x9e04), _FIX(0x9f04),
    _FIX(0x2005), _FIX(0x3105), _FIX(0x3205), _FIX(0x4305), _FIX(0x4405), _FIX(0x5505), _FIX(0x5605), _FIX(0x6705),
    _FIX(0x6805), _FIX(0x7905), _FIX(0x7a05), _FIX(0x8b05), _FIX(0x8c05), _FIX(0x9d05), _FIX(0x9e05), _FIX(0xaf05),
    _FIX(0x3006), _FIX(0x3106), _FIX(0x4206), _FIX(0x4306), _FIX(0x5406), _FIX(0x5506), _FIX(0x6606), _FIX(0x6706),
    _FIX(0x7806), _FIX(0x7906), _FIX(0x8a06), _FIX(0x8b06), _FIX(0x9c06), _FIX(0x9d06), _FIX(0xae06), _FIX(0xaf06),
    _FIX(0x3007), _FIX(0x4107), _FIX(0x4207), _FIX(0x5307), _FIX(0x5407), _FIX(0x6507), _FIX(0x6607), _FIX(0x7707),
    _FIX(0x7807), _FIX(0x8907), _FIX(0x8a07), _FIX(0x9b07), _FIX(0x9c07), _FIX(0xad07), _FIX(0xae07), _FIX(0xbf07),
    _FIX(0x4008), _FIX(0x4108), _FIX(0x5208), _FIX(0x5308), _FIX(0x6408), _FIX(0x6508), _FIX(0x7608), _FIX(0x7708),
    _FIX(0x8808), _FIX(0x8908), _FIX(0x9a08), _FIX(0x9b08), _FIX(0xac08), _FIX(0xad08), _FIX(0xbe08), _FIX(0xbf08),
    _FIX(0x4009), _FIX(0x5109), _FIX(0x5209), _FIX(0x6309), _FIX(0x6409), _FIX(0x7509), _FIX(0x7609), _FIX(0x8709),
    _FIX(0x8809), _FIX(0x9909), _FIX(0x9a09), _FIX(0xab09), _FIX(0xac09), _FIX(0xbd09), _FIX(0xbe09), _FIX(0xcf09),
    _FIX(0x500a), _FIX(0x510a), _FIX(0x620a), _FIX(0x630a), _FIX(0x740a), _FIX(0x750a), _FIX(0x860a), _FIX(0x870a),
    _FIX(0x980a), _FIX(0x990a), _FIX(0xaa0a), _FIX(0xab0a), _FIX(0xbc0a), _FIX(0xbd0a), _FIX(0xce0a), _FIX(0xcf0a),
    _FIX(0x500b), _FIX(0x610b), _FIX(0x620b), _FIX(0x730b), _FIX(0x740b), _FIX(0x850b), _FIX(0x860b), _FIX(0x970b),
    _FIX(0x980b), _FIX(0xa90b), _FIX(0xaa0b), _FIX(0xbb0b), _FIX(0xbc0b), _FIX(0xcd0b), _FIX(0xce0b), _FIX(0xdf0b),
    _FIX(0x600c), _FIX(0x610c), _FIX(0x720c), _FIX(0x730c), _FIX(0x840c), _FIX(0x850c), _FIX(0x960c), _FIX(0x970c),
    _FIX(0xa80c), _FIX(0xa90c), _FIX(0xba0c), _FIX(0xbb0c), _FIX(0xcc0c), _FIX(0xcd0c), _FIX(0xde0c), _FIX(0xdf0c),
    _FIX(0x600d), _FIX(0x710d), _FIX(0x720d), _FIX(0x830d), _FIX(0x840d), _FIX(0x950d), _FIX(0x960d), _FIX(0xa70d),
    _FIX(0xa80d), _FIX(0xb90d), _FIX(0xba0d), _FIX(0xcb0d), _FIX(0xcc0d), _FIX(0xdd0d), _FIX(0xde0d), _FIX(0xef0d),
    _FIX(0x700e), _FIX(0x710e), _FIX(0x820e), _FIX(0x830e), _FIX(0x940e), _FIX(0x950e), _FIX(0xa60e), _FIX(0xa70e),
    _FIX(0xb80e), _FIX(0xb90e), _FIX(0xca0e), _FIX(0xcb0e), _FIX(0xdc0e), _FIX(0xdd0e), _FIX(0xee0e), _FIX(0xef0e),
    _FIX(0x700f), _FIX(0x810f), _FIX(0x820f), _FIX(0x930f), _FIX(0x940f), _FIX(0xa50f), _FIX(0xa60f), _FIX(0xb70f),
    _FIX(0xb80f), _FIX(0xc90f), _FIX(0xca0f), _FIX(0xdb0f), _FIX(0xdc0f), _FIX(0xed0f), _FIX(0xee0f), _FIX(0xff0f),
};
#endif

#if LCD_REAL_WIDTH >= 160*2 && LCD_REAL_HEIGHT >= 80*2
#if _USE_DEVICE_TYPE == 1
#undef  _FIX
#define _FIX(n)     (u16)~(n)
#endif
const u16 table2x_g1[256] =
{
    _FIX(0x0000), _FIX(0x0300), _FIX(0x0c00), _FIX(0x0f00), _FIX(0x3000), _FIX(0x3300), _FIX(0x3c00), _FIX(0x3f00),
    _FIX(0xc000), _FIX(0xc300), _FIX(0xcc00), _FIX(0xcf00), _FIX(0xf000), _FIX(0xf300), _FIX(0xfc00), _FIX(0xff00),
    _FIX(0x0003), _FIX(0x0303), _FIX(0x0c03), _FIX(0x0f03), _FIX(0x3003), _FIX(0x3303), _FIX(0x3c03), _FIX(0x3f03),
    _FIX(0xc003), _FIX(0xc303), _FIX(0xcc03), _FIX(0xcf03), _FIX(0xf003), _FIX(0xf303), _FIX(0xfc03), _FIX(0xff03),
    _FIX(0x000c), _FIX(0x030c), _FIX(0x0c0c), _FIX(0x0f0c), _FIX(0x300c), _FIX(0x330c), _FIX(0x3c0c), _FIX(0x3f0c),
    _FIX(0xc00c), _FIX(0xc30c), _FIX(0xcc0c), _FIX(0xcf0c), _FIX(0xf00c), _FIX(0xf30c), _FIX(0xfc0c), _FIX(0xff0c),
    _FIX(0x000f), _FIX(0x030f), _FIX(0x0c0f), _FIX(0x0f0f), _FIX(0x300f), _FIX(0x330f), _FIX(0x3c0f), _FIX(0x3f0f),
    _FIX(0xc00f), _FIX(0xc30f), _FIX(0xcc0f), _FIX(0xcf0f), _FIX(0xf00f), _FIX(0xf30f), _FIX(0xfc0f), _FIX(0xff0f),
    _FIX(0x0030), _FIX(0x0330), _FIX(0x0c30), _FIX(0x0f30), _FIX(0x3030), _FIX(0x3330), _FIX(0x3c30), _FIX(0x3f30),
    _FIX(0xc030), _FIX(0xc330), _FIX(0xcc30), _FIX(0xcf30), _FIX(0xf030), _FIX(0xf330), _FIX(0xfc30), _FIX(0xff30),
    _FIX(0x0033), _FIX(0x0333), _FIX(0x0c33), _FIX(0x0f33), _FIX(0x3033), _FIX(0x3333), _FIX(0x3c33), _FIX(0x3f33),
    _FIX(0xc033), _FIX(0xc333), _FIX(0xcc33), _FIX(0xcf33), _FIX(0xf033), _FIX(0xf333), _FIX(0xfc33), _FIX(0xff33),
    _FIX(0x003c), _FIX(0x033c), _FIX(0x0c3c), _FIX(0x0f3c), _FIX(0x303c), _FIX(0x333c), _FIX(0x3c3c), _FIX(0x3f3c),
    _FIX(0xc03c), _FIX(0xc33c), _FIX(0xcc3c), _FIX(0xcf3c), _FIX(0xf03c), _FIX(0xf33c), _FIX(0xfc3c), _FIX(0xff3c),
    _FIX(0x003f), _FIX(0x033f), _FIX(0x0c3f), _FIX(0x0f3f), _FIX(0x303f), _FIX(0x333f), _FIX(0x3c3f), _FIX(0x3f3f),
    _FIX(0xc03f), _FIX(0xc33f), _FIX(0xcc3f), _FIX(0xcf3f), _FIX(0xf03f), _FIX(0xf33f), _FIX(0xfc3f), _FIX(0xff3f),
    _FIX(0x00c0), _FIX(0x03c0), _FIX(0x0cc0), _FIX(0x0fc0), _FIX(0x30c0), _FIX(0x33c0), _FIX(0x3cc0), _FIX(0x3fc0),
    _FIX(0xc0c0), _FIX(0xc3c0), _FIX(0xccc0), _FIX(0xcfc0), _FIX(0xf0c0), _FIX(0xf3c0), _FIX(0xfcc0), _FIX(0xffc0),
    _FIX(0x00c3), _FIX(0x03c3), _FIX(0x0cc3), _FIX(0x0fc3), _FIX(0x30c3), _FIX(0x33c3), _FIX(0x3cc3), _FIX(0x3fc3),
    _FIX(0xc0c3), _FIX(0xc3c3), _FIX(0xccc3), _FIX(0xcfc3), _FIX(0xf0c3), _FIX(0xf3c3), _FIX(0xfcc3), _FIX(0xffc3),
    _FIX(0x00cc), _FIX(0x03cc), _FIX(0x0ccc), _FIX(0x0fcc), _FIX(0x30cc), _FIX(0x33cc), _FIX(0x3ccc), _FIX(0x3fcc),
    _FIX(0xc0cc), _FIX(0xc3cc), _FIX(0xcccc), _FIX(0xcfcc), _FIX(0xf0cc), _FIX(0xf3cc), _FIX(0xfccc), _FIX(0xffcc),
    _FIX(0x00cf), _FIX(0x03cf), _FIX(0x0ccf), _FIX(0x0fcf), _FIX(0x30cf), _FIX(0x33cf), _FIX(0x3ccf), _FIX(0x3fcf),
    _FIX(0xc0cf), _FIX(0xc3cf), _FIX(0xcccf), _FIX(0xcfcf), _FIX(0xf0cf), _FIX(0xf3cf), _FIX(0xfccf), _FIX(0xffcf),
    _FIX(0x00f0), _FIX(0x03f0), _FIX(0x0cf0), _FIX(0x0ff0), _FIX(0x30f0), _FIX(0x33f0), _FIX(0x3cf0), _FIX(0x3ff0),
    _FIX(0xc0f0), _FIX(0xc3f0), _FIX(0xccf0), _FIX(0xcff0), _FIX(0xf0f0), _FIX(0xf3f0), _FIX(0xfcf0), _FIX(0xfff0),
    _FIX(0x00f3), _FIX(0x03f3), _FIX(0x0cf3), _FIX(0x0ff3), _FIX(0x30f3), _FIX(0x33f3), _FIX(0x3cf3), _FIX(0x3ff3),
    _FIX(0xc0f3), _FIX(0xc3f3), _FIX(0xccf3), _FIX(0xcff3), _FIX(0xf0f3), _FIX(0xf3f3), _FIX(0xfcf3), _FIX(0xfff3),
    _FIX(0x00fc), _FIX(0x03fc), _FIX(0x0cfc), _FIX(0x0ffc), _FIX(0x30fc), _FIX(0x33fc), _FIX(0x3cfc), _FIX(0x3ffc),
    _FIX(0xc0fc), _FIX(0xc3fc), _FIX(0xccfc), _FIX(0xcffc), _FIX(0xf0fc), _FIX(0xf3fc), _FIX(0xfcfc), _FIX(0xfffc),
    _FIX(0x00ff), _FIX(0x03ff), _FIX(0x0cff), _FIX(0x0fff), _FIX(0x30ff), _FIX(0x33ff), _FIX(0x3cff), _FIX(0x3fff),
    _FIX(0xc0ff), _FIX(0xc3ff), _FIX(0xccff), _FIX(0xcfff), _FIX(0xf0ff), _FIX(0xf3ff), _FIX(0xfcff), _FIX(0xffff),
};

const u16 table2x_g2[256] =
{
    _FIX(0x0000), _FIX(0x0500), _FIX(0x0a00), _FIX(0x0f00), _FIX(0x5000), _FIX(0x5500), _FIX(0x5a00), _FIX(0x5f00),
    _FIX(0xa000), _FIX(0xa500), _FIX(0xaa00), _FIX(0xaf00), _FIX(0xf000), _FIX(0xf500), _FIX(0xfa00), _FIX(0xff00),
    _FIX(0x0005), _FIX(0x0505), _FIX(0x0a05), _FIX(0x0f05), _FIX(0x5005), _FIX(0x5505), _FIX(0x5a05), _FIX(0x5f05),
    _FIX(0xa005), _FIX(0xa505), _FIX(0xaa05), _FIX(0xaf05), _FIX(0xf005), _FIX(0xf505), _FIX(0xfa05), _FIX(0xff05),
    _FIX(0x000a), _FIX(0x050a), _FIX(0x0a0a), _FIX(0x0f0a), _FIX(0x500a), _FIX(0x550a), _FIX(0x5a0a), _FIX(0x5f0a),
    _FIX(0xa00a), _FIX(0xa50a), _FIX(0xaa0a), _FIX(0xaf0a), _FIX(0xf00a), _FIX(0xf50a), _FIX(0xfa0a), _FIX(0xff0a),
    _FIX(0x000f), _FIX(0x050f), _FIX(0x0a0f), _FIX(0x0f0f), _FIX(0x500f), _FIX(0x550f), _FIX(0x5a0f), _FIX(0x5f0f),
    _FIX(0xa00f), _FIX(0xa50f), _FIX(0xaa0f), _FIX(0xaf0f), _FIX(0xf00f), _FIX(0xf50f), _FIX(0xfa0f), _FIX(0xff0f),
    _FIX(0x0050), _FIX(0x0550), _FIX(0x0a50), _FIX(0x0f50), _FIX(0x5050), _FIX(0x5550), _FIX(0x5a50), _FIX(0x5f50),
    _FIX(0xa050), _FIX(0xa550), _FIX(0xaa50), _FIX(0xaf50), _FIX(0xf050), _FIX(0xf550), _FIX(0xfa50), _FIX(0xff50),
    _FIX(0x0055), _FIX(0x0555), _FIX(0x0a55), _FIX(0x0f55), _FIX(0x5055), _FIX(0x5555), _FIX(0x5a55), _FIX(0x5f55),
    _FIX(0xa055), _FIX(0xa555), _FIX(0xaa55), _FIX(0xaf55), _FIX(0xf055), _FIX(0xf555), _FIX(0xfa55), _FIX(0xff55),
    _FIX(0x005a), _FIX(0x055a), _FIX(0x0a5a), _FIX(0x0f5a), _FIX(0x505a), _FIX(0x555a), _FIX(0x5a5a), _FIX(0x5f5a),
    _FIX(0xa05a), _FIX(0xa55a), _FIX(0xaa5a), _FIX(0xaf5a), _FIX(0xf05a), _FIX(0xf55a), _FIX(0xfa5a), _FIX(0xff5a),
    _FIX(0x005f), _FIX(0x055f), _FIX(0x0a5f), _FIX(0x0f5f), _FIX(0x505f), _FIX(0x555f), _FIX(0x5a5f), _FIX(0x5f5f),
    _FIX(0xa05f), _FIX(0xa55f), _FIX(0xaa5f), _FIX(0xaf5f), _FIX(0xf05f), _FIX(0xf55f), _FIX(0xfa5f), _FIX(0xff5f),
    _FIX(0x00a0), _FIX(0x05a0), _FIX(0x0aa0), _FIX(0x0fa0), _FIX(0x50a0), _FIX(0x55a0), _FIX(0x5aa0), _FIX(0x5fa0),
    _FIX(0xa0a0), _FIX(0xa5a0), _FIX(0xaaa0), _FIX(0xafa0), _FIX(0xf0a0), _FIX(0xf5a0), _FIX(0xfaa0), _FIX(0xffa0),
    _FIX(0x00a5), _FIX(0x05a5), _FIX(0x0aa5), _FIX(0x0fa5), _FIX(0x50a5), _FIX(0x55a5), _FIX(0x5aa5), _FIX(0x5fa5),
    _FIX(0xa0a5), _FIX(0xa5a5), _FIX(0xaaa5), _FIX(0xafa5), _FIX(0xf0a5), _FIX(0xf5a5), _FIX(0xfaa5), _FIX(0xffa5),
    _FIX(0x00aa), _FIX(0x05aa), _FIX(0x0aaa), _FIX(0x0faa), _FIX(0x50aa), _FIX(0x55aa), _FIX(0x5aaa), _FIX(0x5faa),
    _FIX(0xa0aa), _FIX(0xa5aa), _FIX(0xaaaa), _FIX(0xafaa), _FIX(0xf0aa), _FIX(0xf5aa), _FIX(0xfaaa), _FIX(0xffaa),
    _FIX(0x00af), _FIX(0x05af), _FIX(0x0aaf), _FIX(0x0faf), _FIX(0x50af), _FIX(0x55af), _FIX(0x5aaf), _FIX(0x5faf),
    _FIX(0xa0af), _FIX(0xa5af), _FIX(0xaaaf), _FIX(0xafaf), _FIX(0xf0af), _FIX(0xf5af), _FIX(0xfaaf), _FIX(0xffaf),
    _FIX(0x00f0), _FIX(0x05f0), _FIX(0x0af0), _FIX(0x0ff0), _FIX(0x50f0), _FIX(0x55f0), _FIX(0x5af0), _FIX(0x5ff0),
    _FIX(0xa0f0), _FIX(0xa5f0), _FIX(0xaaf0), _FIX(0xaff0), _FIX(0xf0f0), _FIX(0xf5f0), _FIX(0xfaf0), _FIX(0xfff0),
    _FIX(0x00f5), _FIX(0x05f5), _FIX(0x0af5), _FIX(0x0ff5), _FIX(0x50f5), _FIX(0x55f5), _FIX(0x5af5), _FIX(0x5ff5),
    _FIX(0xa0f5), _FIX(0xa5f5), _FIX(0xaaf5), _FIX(0xaff5), _FIX(0xf0f5), _FIX(0xf5f5), _FIX(0xfaf5), _FIX(0xfff5),
    _FIX(0x00fa), _FIX(0x05fa), _FIX(0x0afa), _FIX(0x0ffa), _FIX(0x50fa), _FIX(0x55fa), _FIX(0x5afa), _FIX(0x5ffa),
    _FIX(0xa0fa), _FIX(0xa5fa), _FIX(0xaafa), _FIX(0xaffa), _FIX(0xf0fa), _FIX(0xf5fa), _FIX(0xfafa), _FIX(0xfffa),
    _FIX(0x00ff), _FIX(0x05ff), _FIX(0x0aff), _FIX(0x0fff), _FIX(0x50ff), _FIX(0x55ff), _FIX(0x5aff), _FIX(0x5fff),
    _FIX(0xa0ff), _FIX(0xa5ff), _FIX(0xaaff), _FIX(0xafff), _FIX(0xf0ff), _FIX(0xf5ff), _FIX(0xfaff), _FIX(0xffff),
};
#if _USE_DEVICE_TYPE == 2   //NP9588只有16灰度需要反色
#undef  _FIX
#define _FIX(n)     (u16)~(n)
#endif
const u16 table2x_g4[256] =
{
    _FIX(0x0000), _FIX(0x1100), _FIX(0x2200), _FIX(0x3300), _FIX(0x4400), _FIX(0x5500), _FIX(0x6600), _FIX(0x7700),
    _FIX(0x8800), _FIX(0x9900), _FIX(0xaa00), _FIX(0xbb00), _FIX(0xcc00), _FIX(0xdd00), _FIX(0xee00), _FIX(0xff00),
    _FIX(0x0011), _FIX(0x1111), _FIX(0x2211), _FIX(0x3311), _FIX(0x4411), _FIX(0x5511), _FIX(0x6611), _FIX(0x7711),
    _FIX(0x8811), _FIX(0x9911), _FIX(0xaa11), _FIX(0xbb11), _FIX(0xcc11), _FIX(0xdd11), _FIX(0xee11), _FIX(0xff11),
    _FIX(0x0022), _FIX(0x1122), _FIX(0x2222), _FIX(0x3322), _FIX(0x4422), _FIX(0x5522), _FIX(0x6622), _FIX(0x7722),
    _FIX(0x8822), _FIX(0x9922), _FIX(0xaa22), _FIX(0xbb22), _FIX(0xcc22), _FIX(0xdd22), _FIX(0xee22), _FIX(0xff22),
    _FIX(0x0033), _FIX(0x1133), _FIX(0x2233), _FIX(0x3333), _FIX(0x4433), _FIX(0x5533), _FIX(0x6633), _FIX(0x7733),
    _FIX(0x8833), _FIX(0x9933), _FIX(0xaa33), _FIX(0xbb33), _FIX(0xcc33), _FIX(0xdd33), _FIX(0xee33), _FIX(0xff33),
    _FIX(0x0044), _FIX(0x1144), _FIX(0x2244), _FIX(0x3344), _FIX(0x4444), _FIX(0x5544), _FIX(0x6644), _FIX(0x7744),
    _FIX(0x8844), _FIX(0x9944), _FIX(0xaa44), _FIX(0xbb44), _FIX(0xcc44), _FIX(0xdd44), _FIX(0xee44), _FIX(0xff44),
    _FIX(0x0055), _FIX(0x1155), _FIX(0x2255), _FIX(0x3355), _FIX(0x4455), _FIX(0x5555), _FIX(0x6655), _FIX(0x7755),
    _FIX(0x8855), _FIX(0x9955), _FIX(0xaa55), _FIX(0xbb55), _FIX(0xcc55), _FIX(0xdd55), _FIX(0xee55), _FIX(0xff55),
    _FIX(0x0066), _FIX(0x1166), _FIX(0x2266), _FIX(0x3366), _FIX(0x4466), _FIX(0x5566), _FIX(0x6666), _FIX(0x7766),
    _FIX(0x8866), _FIX(0x9966), _FIX(0xaa66), _FIX(0xbb66), _FIX(0xcc66), _FIX(0xdd66), _FIX(0xee66), _FIX(0xff66),
    _FIX(0x0077), _FIX(0x1177), _FIX(0x2277), _FIX(0x3377), _FIX(0x4477), _FIX(0x5577), _FIX(0x6677), _FIX(0x7777),
    _FIX(0x8877), _FIX(0x9977), _FIX(0xaa77), _FIX(0xbb77), _FIX(0xcc77), _FIX(0xdd77), _FIX(0xee77), _FIX(0xff77),
    _FIX(0x0088), _FIX(0x1188), _FIX(0x2288), _FIX(0x3388), _FIX(0x4488), _FIX(0x5588), _FIX(0x6688), _FIX(0x7788),
    _FIX(0x8888), _FIX(0x9988), _FIX(0xaa88), _FIX(0xbb88), _FIX(0xcc88), _FIX(0xdd88), _FIX(0xee88), _FIX(0xff88),
    _FIX(0x0099), _FIX(0x1199), _FIX(0x2299), _FIX(0x3399), _FIX(0x4499), _FIX(0x5599), _FIX(0x6699), _FIX(0x7799),
    _FIX(0x8899), _FIX(0x9999), _FIX(0xaa99), _FIX(0xbb99), _FIX(0xcc99), _FIX(0xdd99), _FIX(0xee99), _FIX(0xff99),
    _FIX(0x00aa), _FIX(0x11aa), _FIX(0x22aa), _FIX(0x33aa), _FIX(0x44aa), _FIX(0x55aa), _FIX(0x66aa), _FIX(0x77aa),
    _FIX(0x88aa), _FIX(0x99aa), _FIX(0xaaaa), _FIX(0xbbaa), _FIX(0xccaa), _FIX(0xddaa), _FIX(0xeeaa), _FIX(0xffaa),
    _FIX(0x00bb), _FIX(0x11bb), _FIX(0x22bb), _FIX(0x33bb), _FIX(0x44bb), _FIX(0x55bb), _FIX(0x66bb), _FIX(0x77bb),
    _FIX(0x88bb), _FIX(0x99bb), _FIX(0xaabb), _FIX(0xbbbb), _FIX(0xccbb), _FIX(0xddbb), _FIX(0xeebb), _FIX(0xffbb),
    _FIX(0x00cc), _FIX(0x11cc), _FIX(0x22cc), _FIX(0x33cc), _FIX(0x44cc), _FIX(0x55cc), _FIX(0x66cc), _FIX(0x77cc),
    _FIX(0x88cc), _FIX(0x99cc), _FIX(0xaacc), _FIX(0xbbcc), _FIX(0xcccc), _FIX(0xddcc), _FIX(0xeecc), _FIX(0xffcc),
    _FIX(0x00dd), _FIX(0x11dd), _FIX(0x22dd), _FIX(0x33dd), _FIX(0x44dd), _FIX(0x55dd), _FIX(0x66dd), _FIX(0x77dd),
    _FIX(0x88dd), _FIX(0x99dd), _FIX(0xaadd), _FIX(0xbbdd), _FIX(0xccdd), _FIX(0xdddd), _FIX(0xeedd), _FIX(0xffdd),
    _FIX(0x00ee), _FIX(0x11ee), _FIX(0x22ee), _FIX(0x33ee), _FIX(0x44ee), _FIX(0x55ee), _FIX(0x66ee), _FIX(0x77ee),
    _FIX(0x88ee), _FIX(0x99ee), _FIX(0xaaee), _FIX(0xbbee), _FIX(0xccee), _FIX(0xddee), _FIX(0xeeee), _FIX(0xffee),
    _FIX(0x00ff), _FIX(0x11ff), _FIX(0x22ff), _FIX(0x33ff), _FIX(0x44ff), _FIX(0x55ff), _FIX(0x66ff), _FIX(0x77ff),
    _FIX(0x88ff), _FIX(0x99ff), _FIX(0xaaff), _FIX(0xbbff), _FIX(0xccff), _FIX(0xddff), _FIX(0xeeff), _FIX(0xffff),
};
#endif

#if LCD_REAL_WIDTH >= 160*3 && LCD_REAL_HEIGHT >= 80*3

#undef  _FIX
#define _FIX(n)     ((u32)((n)/* ^ 0xffffff*/))

const u32 table3x_g1[] =
{
    _FIX(0x000000), _FIX(0x070000), _FIX(0x380000), _FIX(0x3f0000), _FIX(0xc00100), _FIX(0xc70100), _FIX(0xf80100), _FIX(0xff0100),
    _FIX(0x000e00), _FIX(0x070e00), _FIX(0x380e00), _FIX(0x3f0e00), _FIX(0xc00f00), _FIX(0xc70f00), _FIX(0xf80f00), _FIX(0xff0f00),
    _FIX(0x007000), _FIX(0x077000), _FIX(0x387000), _FIX(0x3f7000), _FIX(0xc07100), _FIX(0xc77100), _FIX(0xf87100), _FIX(0xff7100),
    _FIX(0x007e00), _FIX(0x077e00), _FIX(0x387e00), _FIX(0x3f7e00), _FIX(0xc07f00), _FIX(0xc77f00), _FIX(0xf87f00), _FIX(0xff7f00),
    _FIX(0x008003), _FIX(0x078003), _FIX(0x388003), _FIX(0x3f8003), _FIX(0xc08103), _FIX(0xc78103), _FIX(0xf88103), _FIX(0xff8103),
    _FIX(0x008e03), _FIX(0x078e03), _FIX(0x388e03), _FIX(0x3f8e03), _FIX(0xc08f03), _FIX(0xc78f03), _FIX(0xf88f03), _FIX(0xff8f03),
    _FIX(0x00f003), _FIX(0x07f003), _FIX(0x38f003), _FIX(0x3ff003), _FIX(0xc0f103), _FIX(0xc7f103), _FIX(0xf8f103), _FIX(0xfff103),
    _FIX(0x00fe03), _FIX(0x07fe03), _FIX(0x38fe03), _FIX(0x3ffe03), _FIX(0xc0ff03), _FIX(0xc7ff03), _FIX(0xf8ff03), _FIX(0xffff03),
    _FIX(0x00001c), _FIX(0x07001c), _FIX(0x38001c), _FIX(0x3f001c), _FIX(0xc0011c), _FIX(0xc7011c), _FIX(0xf8011c), _FIX(0xff011c),
    _FIX(0x000e1c), _FIX(0x070e1c), _FIX(0x380e1c), _FIX(0x3f0e1c), _FIX(0xc00f1c), _FIX(0xc70f1c), _FIX(0xf80f1c), _FIX(0xff0f1c),
    _FIX(0x00701c), _FIX(0x07701c), _FIX(0x38701c), _FIX(0x3f701c), _FIX(0xc0711c), _FIX(0xc7711c), _FIX(0xf8711c), _FIX(0xff711c),
    _FIX(0x007e1c), _FIX(0x077e1c), _FIX(0x387e1c), _FIX(0x3f7e1c), _FIX(0xc07f1c), _FIX(0xc77f1c), _FIX(0xf87f1c), _FIX(0xff7f1c),
    _FIX(0x00801f), _FIX(0x07801f), _FIX(0x38801f), _FIX(0x3f801f), _FIX(0xc0811f), _FIX(0xc7811f), _FIX(0xf8811f), _FIX(0xff811f),
    _FIX(0x008e1f), _FIX(0x078e1f), _FIX(0x388e1f), _FIX(0x3f8e1f), _FIX(0xc08f1f), _FIX(0xc78f1f), _FIX(0xf88f1f), _FIX(0xff8f1f),
    _FIX(0x00f01f), _FIX(0x07f01f), _FIX(0x38f01f), _FIX(0x3ff01f), _FIX(0xc0f11f), _FIX(0xc7f11f), _FIX(0xf8f11f), _FIX(0xfff11f),
    _FIX(0x00fe1f), _FIX(0x07fe1f), _FIX(0x38fe1f), _FIX(0x3ffe1f), _FIX(0xc0ff1f), _FIX(0xc7ff1f), _FIX(0xf8ff1f), _FIX(0xffff1f),
    _FIX(0x0000e0), _FIX(0x0700e0), _FIX(0x3800e0), _FIX(0x3f00e0), _FIX(0xc001e0), _FIX(0xc701e0), _FIX(0xf801e0), _FIX(0xff01e0),
    _FIX(0x000ee0), _FIX(0x070ee0), _FIX(0x380ee0), _FIX(0x3f0ee0), _FIX(0xc00fe0), _FIX(0xc70fe0), _FIX(0xf80fe0), _FIX(0xff0fe0),
    _FIX(0x0070e0), _FIX(0x0770e0), _FIX(0x3870e0), _FIX(0x3f70e0), _FIX(0xc071e0), _FIX(0xc771e0), _FIX(0xf871e0), _FIX(0xff71e0),
    _FIX(0x007ee0), _FIX(0x077ee0), _FIX(0x387ee0), _FIX(0x3f7ee0), _FIX(0xc07fe0), _FIX(0xc77fe0), _FIX(0xf87fe0), _FIX(0xff7fe0),
    _FIX(0x0080e3), _FIX(0x0780e3), _FIX(0x3880e3), _FIX(0x3f80e3), _FIX(0xc081e3), _FIX(0xc781e3), _FIX(0xf881e3), _FIX(0xff81e3),
    _FIX(0x008ee3), _FIX(0x078ee3), _FIX(0x388ee3), _FIX(0x3f8ee3), _FIX(0xc08fe3), _FIX(0xc78fe3), _FIX(0xf88fe3), _FIX(0xff8fe3),
    _FIX(0x00f0e3), _FIX(0x07f0e3), _FIX(0x38f0e3), _FIX(0x3ff0e3), _FIX(0xc0f1e3), _FIX(0xc7f1e3), _FIX(0xf8f1e3), _FIX(0xfff1e3),
    _FIX(0x00fee3), _FIX(0x07fee3), _FIX(0x38fee3), _FIX(0x3ffee3), _FIX(0xc0ffe3), _FIX(0xc7ffe3), _FIX(0xf8ffe3), _FIX(0xffffe3),
    _FIX(0x0000fc), _FIX(0x0700fc), _FIX(0x3800fc), _FIX(0x3f00fc), _FIX(0xc001fc), _FIX(0xc701fc), _FIX(0xf801fc), _FIX(0xff01fc),
    _FIX(0x000efc), _FIX(0x070efc), _FIX(0x380efc), _FIX(0x3f0efc), _FIX(0xc00ffc), _FIX(0xc70ffc), _FIX(0xf80ffc), _FIX(0xff0ffc),
    _FIX(0x0070fc), _FIX(0x0770fc), _FIX(0x3870fc), _FIX(0x3f70fc), _FIX(0xc071fc), _FIX(0xc771fc), _FIX(0xf871fc), _FIX(0xff71fc),
    _FIX(0x007efc), _FIX(0x077efc), _FIX(0x387efc), _FIX(0x3f7efc), _FIX(0xc07ffc), _FIX(0xc77ffc), _FIX(0xf87ffc), _FIX(0xff7ffc),
    _FIX(0x0080ff), _FIX(0x0780ff), _FIX(0x3880ff), _FIX(0x3f80ff), _FIX(0xc081ff), _FIX(0xc781ff), _FIX(0xf881ff), _FIX(0xff81ff),
    _FIX(0x008eff), _FIX(0x078eff), _FIX(0x388eff), _FIX(0x3f8eff), _FIX(0xc08fff), _FIX(0xc78fff), _FIX(0xf88fff), _FIX(0xff8fff),
    _FIX(0x00f0ff), _FIX(0x07f0ff), _FIX(0x38f0ff), _FIX(0x3ff0ff), _FIX(0xc0f1ff), _FIX(0xc7f1ff), _FIX(0xf8f1ff), _FIX(0xfff1ff),
    _FIX(0x00feff), _FIX(0x07feff), _FIX(0x38feff), _FIX(0x3ffeff), _FIX(0xc0ffff), _FIX(0xc7ffff), _FIX(0xf8ffff), _FIX(0xffffff),
};
const u32 table3x_g2[] =
{
    _FIX(0x000000), _FIX(0x150000), _FIX(0x2a0000), _FIX(0x3f0000), _FIX(0x400500), _FIX(0x550500), _FIX(0x6a0500), _FIX(0x7f0500),
    _FIX(0x800a00), _FIX(0x950a00), _FIX(0xaa0a00), _FIX(0xbf0a00), _FIX(0xc00f00), _FIX(0xd50f00), _FIX(0xea0f00), _FIX(0xff0f00),
    _FIX(0x005001), _FIX(0x155001), _FIX(0x2a5001), _FIX(0x3f5001), _FIX(0x405501), _FIX(0x555501), _FIX(0x6a5501), _FIX(0x7f5501),
    _FIX(0x805a01), _FIX(0x955a01), _FIX(0xaa5a01), _FIX(0xbf5a01), _FIX(0xc05f01), _FIX(0xd55f01), _FIX(0xea5f01), _FIX(0xff5f01),
    _FIX(0x00a002), _FIX(0x15a002), _FIX(0x2aa002), _FIX(0x3fa002), _FIX(0x40a502), _FIX(0x55a502), _FIX(0x6aa502), _FIX(0x7fa502),
    _FIX(0x80aa02), _FIX(0x95aa02), _FIX(0xaaaa02), _FIX(0xbfaa02), _FIX(0xc0af02), _FIX(0xd5af02), _FIX(0xeaaf02), _FIX(0xffaf02),
    _FIX(0x00f003), _FIX(0x15f003), _FIX(0x2af003), _FIX(0x3ff003), _FIX(0x40f503), _FIX(0x55f503), _FIX(0x6af503), _FIX(0x7ff503),
    _FIX(0x80fa03), _FIX(0x95fa03), _FIX(0xaafa03), _FIX(0xbffa03), _FIX(0xc0ff03), _FIX(0xd5ff03), _FIX(0xeaff03), _FIX(0xffff03),
    _FIX(0x000054), _FIX(0x150054), _FIX(0x2a0054), _FIX(0x3f0054), _FIX(0x400554), _FIX(0x550554), _FIX(0x6a0554), _FIX(0x7f0554),
    _FIX(0x800a54), _FIX(0x950a54), _FIX(0xaa0a54), _FIX(0xbf0a54), _FIX(0xc00f54), _FIX(0xd50f54), _FIX(0xea0f54), _FIX(0xff0f54),
    _FIX(0x005055), _FIX(0x155055), _FIX(0x2a5055), _FIX(0x3f5055), _FIX(0x405555), _FIX(0x555555), _FIX(0x6a5555), _FIX(0x7f5555),
    _FIX(0x805a55), _FIX(0x955a55), _FIX(0xaa5a55), _FIX(0xbf5a55), _FIX(0xc05f55), _FIX(0xd55f55), _FIX(0xea5f55), _FIX(0xff5f55),
    _FIX(0x00a056), _FIX(0x15a056), _FIX(0x2aa056), _FIX(0x3fa056), _FIX(0x40a556), _FIX(0x55a556), _FIX(0x6aa556), _FIX(0x7fa556),
    _FIX(0x80aa56), _FIX(0x95aa56), _FIX(0xaaaa56), _FIX(0xbfaa56), _FIX(0xc0af56), _FIX(0xd5af56), _FIX(0xeaaf56), _FIX(0xffaf56),
    _FIX(0x00f057), _FIX(0x15f057), _FIX(0x2af057), _FIX(0x3ff057), _FIX(0x40f557), _FIX(0x55f557), _FIX(0x6af557), _FIX(0x7ff557),
    _FIX(0x80fa57), _FIX(0x95fa57), _FIX(0xaafa57), _FIX(0xbffa57), _FIX(0xc0ff57), _FIX(0xd5ff57), _FIX(0xeaff57), _FIX(0xffff57),
    _FIX(0x0000a8), _FIX(0x1500a8), _FIX(0x2a00a8), _FIX(0x3f00a8), _FIX(0x4005a8), _FIX(0x5505a8), _FIX(0x6a05a8), _FIX(0x7f05a8),
    _FIX(0x800aa8), _FIX(0x950aa8), _FIX(0xaa0aa8), _FIX(0xbf0aa8), _FIX(0xc00fa8), _FIX(0xd50fa8), _FIX(0xea0fa8), _FIX(0xff0fa8),
    _FIX(0x0050a9), _FIX(0x1550a9), _FIX(0x2a50a9), _FIX(0x3f50a9), _FIX(0x4055a9), _FIX(0x5555a9), _FIX(0x6a55a9), _FIX(0x7f55a9),
    _FIX(0x805aa9), _FIX(0x955aa9), _FIX(0xaa5aa9), _FIX(0xbf5aa9), _FIX(0xc05fa9), _FIX(0xd55fa9), _FIX(0xea5fa9), _FIX(0xff5fa9),
    _FIX(0x00a0aa), _FIX(0x15a0aa), _FIX(0x2aa0aa), _FIX(0x3fa0aa), _FIX(0x40a5aa), _FIX(0x55a5aa), _FIX(0x6aa5aa), _FIX(0x7fa5aa),
    _FIX(0x80aaaa), _FIX(0x95aaaa), _FIX(0xaaaaaa), _FIX(0xbfaaaa), _FIX(0xc0afaa), _FIX(0xd5afaa), _FIX(0xeaafaa), _FIX(0xffafaa),
    _FIX(0x00f0ab), _FIX(0x15f0ab), _FIX(0x2af0ab), _FIX(0x3ff0ab), _FIX(0x40f5ab), _FIX(0x55f5ab), _FIX(0x6af5ab), _FIX(0x7ff5ab),
    _FIX(0x80faab), _FIX(0x95faab), _FIX(0xaafaab), _FIX(0xbffaab), _FIX(0xc0ffab), _FIX(0xd5ffab), _FIX(0xeaffab), _FIX(0xffffab),
    _FIX(0x0000fc), _FIX(0x1500fc), _FIX(0x2a00fc), _FIX(0x3f00fc), _FIX(0x4005fc), _FIX(0x5505fc), _FIX(0x6a05fc), _FIX(0x7f05fc),
    _FIX(0x800afc), _FIX(0x950afc), _FIX(0xaa0afc), _FIX(0xbf0afc), _FIX(0xc00ffc), _FIX(0xd50ffc), _FIX(0xea0ffc), _FIX(0xff0ffc),
    _FIX(0x0050fd), _FIX(0x1550fd), _FIX(0x2a50fd), _FIX(0x3f50fd), _FIX(0x4055fd), _FIX(0x5555fd), _FIX(0x6a55fd), _FIX(0x7f55fd),
    _FIX(0x805afd), _FIX(0x955afd), _FIX(0xaa5afd), _FIX(0xbf5afd), _FIX(0xc05ffd), _FIX(0xd55ffd), _FIX(0xea5ffd), _FIX(0xff5ffd),
    _FIX(0x00a0fe), _FIX(0x15a0fe), _FIX(0x2aa0fe), _FIX(0x3fa0fe), _FIX(0x40a5fe), _FIX(0x55a5fe), _FIX(0x6aa5fe), _FIX(0x7fa5fe),
    _FIX(0x80aafe), _FIX(0x95aafe), _FIX(0xaaaafe), _FIX(0xbfaafe), _FIX(0xc0affe), _FIX(0xd5affe), _FIX(0xeaaffe), _FIX(0xffaffe),
    _FIX(0x00f0ff), _FIX(0x15f0ff), _FIX(0x2af0ff), _FIX(0x3ff0ff), _FIX(0x40f5ff), _FIX(0x55f5ff), _FIX(0x6af5ff), _FIX(0x7ff5ff),
    _FIX(0x80faff), _FIX(0x95faff), _FIX(0xaafaff), _FIX(0xbffaff), _FIX(0xc0ffff), _FIX(0xd5ffff), _FIX(0xeaffff), _FIX(0xffffff),
};
#if _USE_DEVICE_TYPE == 2   //NP9588只有16灰度需要反色
#undef  _FIX
#define _FIX(n)     ((u32)((n) ^ 0xffffff))
#endif
const u32 table3x_g4[] =
{
    _FIX(0x000000), _FIX(0x110100), _FIX(0x220200), _FIX(0x330300), _FIX(0x440400), _FIX(0x550500), _FIX(0x660600), _FIX(0x770700),
    _FIX(0x880800), _FIX(0x990900), _FIX(0xaa0a00), _FIX(0xbb0b00), _FIX(0xcc0c00), _FIX(0xdd0d00), _FIX(0xee0e00), _FIX(0xff0f00),
    _FIX(0x001011), _FIX(0x111111), _FIX(0x221211), _FIX(0x331311), _FIX(0x441411), _FIX(0x551511), _FIX(0x661611), _FIX(0x771711),
    _FIX(0x881811), _FIX(0x991911), _FIX(0xaa1a11), _FIX(0xbb1b11), _FIX(0xcc1c11), _FIX(0xdd1d11), _FIX(0xee1e11), _FIX(0xff1f11),
    _FIX(0x002022), _FIX(0x112122), _FIX(0x222222), _FIX(0x332322), _FIX(0x442422), _FIX(0x552522), _FIX(0x662622), _FIX(0x772722),
    _FIX(0x882822), _FIX(0x992922), _FIX(0xaa2a22), _FIX(0xbb2b22), _FIX(0xcc2c22), _FIX(0xdd2d22), _FIX(0xee2e22), _FIX(0xff2f22),
    _FIX(0x003033), _FIX(0x113133), _FIX(0x223233), _FIX(0x333333), _FIX(0x443433), _FIX(0x553533), _FIX(0x663633), _FIX(0x773733),
    _FIX(0x883833), _FIX(0x993933), _FIX(0xaa3a33), _FIX(0xbb3b33), _FIX(0xcc3c33), _FIX(0xdd3d33), _FIX(0xee3e33), _FIX(0xff3f33),
    _FIX(0x004044), _FIX(0x114144), _FIX(0x224244), _FIX(0x334344), _FIX(0x444444), _FIX(0x554544), _FIX(0x664644), _FIX(0x774744),
    _FIX(0x884844), _FIX(0x994944), _FIX(0xaa4a44), _FIX(0xbb4b44), _FIX(0xcc4c44), _FIX(0xdd4d44), _FIX(0xee4e44), _FIX(0xff4f44),
    _FIX(0x005055), _FIX(0x115155), _FIX(0x225255), _FIX(0x335355), _FIX(0x445455), _FIX(0x555555), _FIX(0x665655), _FIX(0x775755),
    _FIX(0x885855), _FIX(0x995955), _FIX(0xaa5a55), _FIX(0xbb5b55), _FIX(0xcc5c55), _FIX(0xdd5d55), _FIX(0xee5e55), _FIX(0xff5f55),
    _FIX(0x006066), _FIX(0x116166), _FIX(0x226266), _FIX(0x336366), _FIX(0x446466), _FIX(0x556566), _FIX(0x666666), _FIX(0x776766),
    _FIX(0x886866), _FIX(0x996966), _FIX(0xaa6a66), _FIX(0xbb6b66), _FIX(0xcc6c66), _FIX(0xdd6d66), _FIX(0xee6e66), _FIX(0xff6f66),
    _FIX(0x007077), _FIX(0x117177), _FIX(0x227277), _FIX(0x337377), _FIX(0x447477), _FIX(0x557577), _FIX(0x667677), _FIX(0x777777),
    _FIX(0x887877), _FIX(0x997977), _FIX(0xaa7a77), _FIX(0xbb7b77), _FIX(0xcc7c77), _FIX(0xdd7d77), _FIX(0xee7e77), _FIX(0xff7f77),
    _FIX(0x008088), _FIX(0x118188), _FIX(0x228288), _FIX(0x338388), _FIX(0x448488), _FIX(0x558588), _FIX(0x668688), _FIX(0x778788),
    _FIX(0x888888), _FIX(0x998988), _FIX(0xaa8a88), _FIX(0xbb8b88), _FIX(0xcc8c88), _FIX(0xdd8d88), _FIX(0xee8e88), _FIX(0xff8f88),
    _FIX(0x009099), _FIX(0x119199), _FIX(0x229299), _FIX(0x339399), _FIX(0x449499), _FIX(0x559599), _FIX(0x669699), _FIX(0x779799),
    _FIX(0x889899), _FIX(0x999999), _FIX(0xaa9a99), _FIX(0xbb9b99), _FIX(0xcc9c99), _FIX(0xdd9d99), _FIX(0xee9e99), _FIX(0xff9f99),
    _FIX(0x00a0aa), _FIX(0x11a1aa), _FIX(0x22a2aa), _FIX(0x33a3aa), _FIX(0x44a4aa), _FIX(0x55a5aa), _FIX(0x66a6aa), _FIX(0x77a7aa),
    _FIX(0x88a8aa), _FIX(0x99a9aa), _FIX(0xaaaaaa), _FIX(0xbbabaa), _FIX(0xccacaa), _FIX(0xddadaa), _FIX(0xeeaeaa), _FIX(0xffafaa),
    _FIX(0x00b0bb), _FIX(0x11b1bb), _FIX(0x22b2bb), _FIX(0x33b3bb), _FIX(0x44b4bb), _FIX(0x55b5bb), _FIX(0x66b6bb), _FIX(0x77b7bb),
    _FIX(0x88b8bb), _FIX(0x99b9bb), _FIX(0xaababb), _FIX(0xbbbbbb), _FIX(0xccbcbb), _FIX(0xddbdbb), _FIX(0xeebebb), _FIX(0xffbfbb),
    _FIX(0x00c0cc), _FIX(0x11c1cc), _FIX(0x22c2cc), _FIX(0x33c3cc), _FIX(0x44c4cc), _FIX(0x55c5cc), _FIX(0x66c6cc), _FIX(0x77c7cc),
    _FIX(0x88c8cc), _FIX(0x99c9cc), _FIX(0xaacacc), _FIX(0xbbcbcc), _FIX(0xcccccc), _FIX(0xddcdcc), _FIX(0xeececc), _FIX(0xffcfcc),
    _FIX(0x00d0dd), _FIX(0x11d1dd), _FIX(0x22d2dd), _FIX(0x33d3dd), _FIX(0x44d4dd), _FIX(0x55d5dd), _FIX(0x66d6dd), _FIX(0x77d7dd),
    _FIX(0x88d8dd), _FIX(0x99d9dd), _FIX(0xaadadd), _FIX(0xbbdbdd), _FIX(0xccdcdd), _FIX(0xdddddd), _FIX(0xeededd), _FIX(0xffdfdd),
    _FIX(0x00e0ee), _FIX(0x11e1ee), _FIX(0x22e2ee), _FIX(0x33e3ee), _FIX(0x44e4ee), _FIX(0x55e5ee), _FIX(0x66e6ee), _FIX(0x77e7ee),
    _FIX(0x88e8ee), _FIX(0x99e9ee), _FIX(0xaaeaee), _FIX(0xbbebee), _FIX(0xccecee), _FIX(0xddedee), _FIX(0xeeeeee), _FIX(0xffefee),
    _FIX(0x00f0ff), _FIX(0x11f1ff), _FIX(0x22f2ff), _FIX(0x33f3ff), _FIX(0x44f4ff), _FIX(0x55f5ff), _FIX(0x66f6ff), _FIX(0x77f7ff),
    _FIX(0x88f8ff), _FIX(0x99f9ff), _FIX(0xaafaff), _FIX(0xbbfbff), _FIX(0xccfcff), _FIX(0xddfdff), _FIX(0xeefeff), _FIX(0xffffff),
};
#endif
#undef  _FIX

void _RefreshLcd(void)
{
    if (need_update_lcd)
    {//debug: hack
        need_update_lcd = 2;
        Refresh();
    }
}

static void _fix_bug()
{
}

void Refresh(void)
{
    s16 clip_x0, clip_y0, clip_x1, clip_y1;
#ifndef WIN32
    //SysWatchClear();
#endif
    //
    /*clip_lcd_x0 = 0;
    clip_lcd_y0 = 0;
    clip_lcd_x1 = _lcd_w;
    clip_lcd_y1 = _lcd_h;
    clip_buf_x0 = 0;
    clip_buf_y0 = 0;
    clip_buf_x1 = _lcd_w;
    clip_buf_y1 = _lcd_h;*/
    //
    if (need_update_lcd == 2)
    {
        clip_x0 = clip_lcd_x0; clip_y0 = clip_lcd_y0; clip_x1 = clip_lcd_x1; clip_y1 = clip_lcd_y1;
    }
    else
    {
        clip_x0 = clip_buf_x0; clip_y0 = clip_buf_y0; clip_x1 = clip_buf_x1; clip_y1 = clip_buf_y1;
    }
    if (_lava_printf_cls == 0) _lava_printf_cls = 1;
    if (clip_x0 < 0) clip_x0 = 0;
    if (clip_x1 >= _lcd_w) clip_x1 = _lcd_w - 1;
    if (clip_y0 < 0) clip_y0 = 0;
    if (clip_y1 >= _lcd_h) clip_y1 = _lcd_h - 1;
    if (clip_x0 <= clip_x1 && clip_y0 <= clip_y1)
    {
        int x, y;
        u32 offset;
        u8 *gbuf, *gbuf_base;
        u8 *bmp, *bmp_base;
        u16 lcd_real_wb;
        u8 screen_scale, screen_scale_h , add_x;
    #if LCD_REAL_WIDTH >= 160*3 && LCD_REAL_HEIGHT >= 80*3
        if (_lcd_w <= LCD_REAL_WIDTH / 3 && _lcd_h <= LCD_REAL_HEIGHT / 3)
        {
            screen_scale = 3;
            screen_scale_h = _lcd_h <= LCD_REAL_HEIGHT / 4 ? 4 : 3; //3:注意改成3 或者4时, 下方的显示函数对应行也需要增减
        }
        else
    #endif
        if (_lcd_w <= LCD_REAL_WIDTH / 2 && _lcd_h <= LCD_REAL_HEIGHT / 2)
        {
            screen_scale = 2;
            screen_scale_h = 2;
        }
        else
        {
            screen_scale = 1;
            screen_scale_h = 1;
        }
        //
        add_x = and_mask + 1;
        add_x *= 4; //32位加速, 8/4/2 -> 32/16/8
        clip_x0 &= ~(add_x - 1);
        //
        //clip_x0 &= ~and_mask;
        offset = LCD_BUF_ADD + LCD_VRAM_WB * clip_y0 + (clip_x0 >> r_shift);
        bmp_base = LCD_MEM + offset;
        //
        if (need_update_lcd != 2)
        {// BUF
            int clip_wb = (clip_x1 - clip_x0 + add_x) >> r_shift;
            for (y = clip_y0; y <= clip_y1; y++)
            {
                memcpy(LCD_MEM + offset, LCD_BUF + offset, clip_wb);
                offset += LCD_VRAM_WB;
            }
        }
    #if LCD_REAL_WIDTH == 240 && LCD_REAL_HEIGHT == 160
        if (_lcd_w == 160 && _lcd_h == 80)
        {// 9288T的特定分辨率的特殊缩放, 以4灰度模式为基础进行, 160*80 -> 240*160
            bmp_base -= (clip_x0 >> r_shift);
            if (_lava_graph_mode == 1)
            {
                const u32* table1x5 = _cpu_2x_enabled == 0 ? table1x5_g1 : table1x5_g1_bold;
                lcd_real_wb = LCD_REAL_WIDTH / 4;
                gbuf_base = _HW_GBUF + lcd_real_wb * (clip_y0 * 2 /*+ y0*/);
                for (y = clip_y0; y <= clip_y1; y++)
                {
                    gbuf = gbuf_base;
                    gbuf_base += lcd_real_wb * 2;
                    bmp = bmp_base;
                    bmp_base += LCD_VRAM_WB;
                    for (x = 0; x <= clip_x1; x += 32/*add_x*/)
                    {
                        u32 A = table1x5[*bmp++];
                        u32 B = table1x5[*bmp++];
                        u32 C = table1x5[*bmp++];
                        u32 D = table1x5[*bmp++];
                        *(u32*)(gbuf + lcd_real_wb) = *(u32*)gbuf = A | B<<24;
                        gbuf += 4;
                        *(u32*)(gbuf + lcd_real_wb) = *(u32*)gbuf = B>>8 | C<<16;
                        gbuf += 4;
                        *(u32*)(gbuf + lcd_real_wb) = *(u32*)gbuf = C>>16 | D<<8;
                        gbuf += 4;
                    }
                }
            }
            else //if (_lava_graph_mode == 2 || _lava_graph_mode == 4)
            {
                const u16* table1x5_a;
                const u16* table1x5_b;
                switch (_lava_graph_mode)
                {
                    default:
                    //case 1: table1x5_a = table1x5_g1_a; table1x5_b = table1x5_g1_b; add_x = 64; break;
                    case 2: table1x5_a = table1x5_g2_a; table1x5_b = table1x5_g2_b; add_x = 32; break;
                    case 4: table1x5_a = table1x5_g4_a; table1x5_b = table1x5_g4_b; add_x = 16; break;
                }
                lcd_real_wb = LCD_REAL_WIDTH / (and_mask + 1);
                gbuf_base = _HW_GBUF + lcd_real_wb * (clip_y0 * 2 /*+ y0*/);
                for (y = clip_y0; y <= clip_y1; y++)
                {
                    gbuf = gbuf_base;
                    gbuf_base += lcd_real_wb * 2;
                    bmp = bmp_base;
                    bmp_base += LCD_VRAM_WB;
                    for (x = 0; x <= clip_x1; x += add_x)
                    {
                        u32 A, B, C, D;
                        A = table1x5_a[*(bmp+0)] | table1x5_b[*(bmp+1)] << 8;
                        B = table1x5_a[*(bmp+2)] | table1x5_b[*(bmp+3)] << 8;
                        C = table1x5_a[*(bmp+4)] | table1x5_b[*(bmp+5)] << 8;
                        D = table1x5_a[*(bmp+6)] | table1x5_b[*(bmp+7)] << 8;
                        bmp += 8;
                        *(u32*)(gbuf + lcd_real_wb) = *(u32*)gbuf = A | B<<24;
                        gbuf += 4;
                        *(u32*)(gbuf + lcd_real_wb) = *(u32*)gbuf = B>>8 | C<<16;
                        gbuf += 4;
                        *(u32*)(gbuf + lcd_real_wb) = *(u32*)gbuf = C>>16 | D<<8;
                        gbuf += 4;
                    }
                }
            }
        } 
        else
    #endif
    /*#if LCD_REAL_WIDTH == 480 && LCD_REAL_HEIGHT == 320
        if (_lcd_w == 160 && _lcd_h == 80)
        {
            static const u32 table3x_g1_g16[] =
            {//   EFCDAB    EFCDAB    EFCDAB    EFCDAB
            #if 0
                0xffffff, 0x08f0ff, 0xff8f00, 0x088000  //有间隙
            #else
                0xffffff, 0x00f0ff, 0xff0f00, 0x000000  //无间隙
            #endif
            };
            x = (LCD_REAL_WIDTH - _lcd_w * screen_scale) / 2;
            y = (LCD_REAL_HEIGHT - _lcd_h * screen_scale_h) / 2;
            lcd_real_wb = LCD_REAL_WIDTH / 2;
            gbuf_base = _HW_GBUF + lcd_real_wb * (clip_y0 * screen_scale_h + y) + (x >> 1);
            bmp_base -= (clip_x0 >> r_shift);
            if (_lava_graph_mode == 1)
            {
                for (y = clip_y0; y <= clip_y1; y++)
                {
                    gbuf = gbuf_base;
                    gbuf_base += lcd_real_wb * screen_scale_h;
                    bmp = bmp_base;
                    bmp_base += LCD_VRAM_WB;
                    for (x = 0; x <= clip_x1; x += 8)
                    {
                        u32 A, B, C, D;
                        u8 dat = *bmp++;
                        A = table3x_g1_g16[dat >> 6];
                        B = table3x_g1_g16[(dat >> 4) & 3];
                        C = table3x_g1_g16[(dat >> 2) & 3];
                        D = table3x_g1_g16[dat & 3];
                        A |= B << 24;
                        *(u32*)gbuf = A; *(u32*)(gbuf + lcd_real_wb) = A; *(u32*)(gbuf + (lcd_real_wb << 1)) = A; *(u32*)(gbuf + (lcd_real_wb * 3)) = A;//~(~A & 0x077000);
                        gbuf += 4;
                        A = B >> 8 | C << 16;
                        *(u32*)gbuf = A; *(u32*)(gbuf + lcd_real_wb) = A; *(u32*)(gbuf + (lcd_real_wb << 1)) = A; *(u32*)(gbuf + (lcd_real_wb * 3)) = A;//~(~A & 0x077000);
                        gbuf += 4;
                        A = C >> 16 | D << 8;
                        *(u32*)gbuf = A; *(u32*)(gbuf + lcd_real_wb) = A; *(u32*)(gbuf + (lcd_real_wb << 1)) = A; *(u32*)(gbuf + (lcd_real_wb * 3)) = A;//~(~A & 0x077000);
                        gbuf += 4;
                    }
                }
            }
        } 
        else
    #endif*/
        {
            x = (LCD_REAL_WIDTH - _lcd_w * screen_scale) / 2; x &= ~(add_x - 1);
            y = (LCD_REAL_HEIGHT - _lcd_h * screen_scale_h) / 2;
            lcd_real_wb = LCD_REAL_WIDTH / (and_mask + 1);
            gbuf_base = _HW_GBUF + lcd_real_wb * (clip_y0 * screen_scale_h + y) + ((clip_x0 * screen_scale + x) >> r_shift);
            if (screen_scale == 1)
            {
            #if _USE_DEVICE_TYPE == 1
                #define _FIX16(n)   ~(n)
            #elif _USE_DEVICE_TYPE == 2
                u32 xor;
                xor = _lava_graph_mode >= 4 ? 0xffffffff : 0;
                #define _FIX16(n)   ((n) ^ xor)
            #else
                #define _FIX16(n)   (n)
            #endif
                add_x >>= 1;    //240*160时, 宽度不是32的倍数, 需要降级为16点操作
                for (y = clip_y0; y <= clip_y1; y++)
                {
                    gbuf = gbuf_base;
                    gbuf_base += lcd_real_wb;
                    bmp = bmp_base;
                    bmp_base += LCD_VRAM_WB;
                    for (x = clip_x0; x <= clip_x1; x += add_x)
                    {
                        *(u16*)gbuf = _FIX16(*(u16*)bmp);
                        gbuf += 2;
                        bmp += 2;
                    }
                }
                #undef  _FIX16
            }
        #if LCD_REAL_WIDTH >= 160*2 && LCD_REAL_HEIGHT >= 80*2
            else if (screen_scale == 2)
            {
                const u16* table2x;
                switch (_lava_graph_mode)
                {
                    default: 
                    case 1: table2x = table2x_g1; break;
                    case 2: table2x = table2x_g2; break;
                    case 4: table2x = table2x_g4; break;
                }
                add_x >>= 1;    //240*160时, 宽度不是32的倍数, 需要降级为16点操作
                for (y = clip_y0; y <= clip_y1; y++)
                {
                    gbuf = gbuf_base;
                    gbuf_base += lcd_real_wb + lcd_real_wb;
                    bmp = bmp_base;
                    bmp_base += LCD_VRAM_WB;
                    for (x = clip_x0; x <= clip_x1; x += add_x)
                    {
                        u32 A;
                        A = table2x[*bmp++];
                        A = table2x[*bmp++] << 16 | A;
                        *(u32*)(gbuf + lcd_real_wb) = *(u32*)gbuf = A;
                        gbuf += 4;
                    }
                }
            }
        #endif
        #if LCD_REAL_WIDTH >= 160*3 && LCD_REAL_HEIGHT >= 80*3
            else if (screen_scale == 3)
            {
                int wb_add;
                const u32* table3x;
                switch (_lava_graph_mode)
                {
                    default:
                    case 1: table3x = table3x_g1; break;
                    case 2: table3x = table3x_g2; break;
                    case 4: table3x = table3x_g4; break;
                }
                wb_add = lcd_real_wb * (screen_scale_h - 1);
                for (y = clip_y0; y <= clip_y1; y++)
                {
                    gbuf = gbuf_base;
                    gbuf_base += lcd_real_wb + wb_add;   //3x / 4x
                    bmp = bmp_base;
                    bmp_base += LCD_VRAM_WB;
                    for (x = clip_x0; x <= clip_x1; x += add_x)
                    {
                        u32 A, B, C, D;
                        A = table3x[*bmp++];
                        B = table3x[*bmp++];
                        C = table3x[*bmp++];
                        D = table3x[*bmp++];
                        A |= B<<24;
                        *(u32*)gbuf = A; *(u32*)(gbuf + lcd_real_wb) = A; *(u32*)(gbuf + (lcd_real_wb<<1)) = A; *(u32*)(gbuf + wb_add) = A;
                        gbuf += 4;
                        A = B>>8 | C<<16;
                        *(u32*)gbuf = A; *(u32*)(gbuf + lcd_real_wb) = A; *(u32*)(gbuf + (lcd_real_wb<<1)) = A; *(u32*)(gbuf + wb_add) = A;
                        gbuf += 4;
                        A = C>>16 | D<<8;
                        *(u32*)gbuf = A; *(u32*)(gbuf + lcd_real_wb) = A; *(u32*)(gbuf + (lcd_real_wb<<1)) = A; *(u32*)(gbuf + wb_add) = A;
                        gbuf += 4;
                    }
                }
                //_fix_bug(); //修复无法开机的bug, 不要删除此句
            }
        #endif
        }
        if (gbuf + lcd_real_wb * (screen_scale_h - 1) > _HW_GBUF + LCD_REAL_WIDTH / 2 * LCD_REAL_HEIGHT)
        {// 奇怪的BUG, 加了函数调用(哪怕不被执行), bug就消失, 就能正常开机
            lava_exit(0);
        }
    #if _USE_DEVICE_TYPE == 0
        if (_cpu_type == _CPU_PC)
        {
            GraphEnableRefresh();
            GraphDisableRefresh();
        }
    #endif
    }
    //
    if (need_update_lcd == 2)
    {// LCD如果刷新, 下次刷新BUF时需要更新对应区域
        clip_type = 0; //BUF
        update_clip(clip_lcd_x0, clip_lcd_y0, clip_lcd_x1, clip_lcd_y1);
    }
    else
    {// BUF
        clip_buf_x0 = _lcd_w;
        clip_buf_y0 = _lcd_h;
        clip_buf_x1 = 0;
        clip_buf_y1 = 0;
    }
    clip_lcd_x0 = _lcd_w;
    clip_lcd_y0 = _lcd_h;
    clip_lcd_x1 = 0;
    clip_lcd_y1 = 0;
    need_update_lcd = 0;
}

#if _USE_TIMER != 0
static u32 _Delay_Count = 600;//实测60秒只用了55秒, 偏快一点
volatile u16 _System_Tick;
static HTIMER hTimer = NULL;
static void _Delay_Callback(void* hParam, UINT16 wID)
{
#ifndef WIN32
    SysWatchClear();
#endif
    _System_Tick++;
}
#endif

static void _Delay_DeInit(void)
{
#if _USE_TIMER != 0
    if (hTimer != NULL)
    {
        TimStopTimer(hTimer);
        TimDestroyTimer(hTimer);
        hTimer = NULL;
    }
#endif
}

static u32 _delay_count;
void _Delay_Test(void)
{
#if _USE_TIMER != 0
#ifdef  WIN32
    int interval = 59;//PC1秒16~18次变化, 算17, 1000/17=58.8ms, 为了快一点设成59ms
#else
    int interval = 32;//实机测试1秒32次变化, 1000ms/32=31.25ms, 为了快一点设到32ms
#endif
    u16 count = _System_Tick;
    while (_System_Tick == count);
    //
    _Delay_Count = 0;
    count = _System_Tick;
    while (_System_Tick == count)
    {
        _Delay_Count++;
    }
    _delay_count = _Delay_Count;
    _Delay_Count /= interval;
#ifndef WIN32
    _Delay_Count = _Delay_Count * 32 / 72; //实机测试后按比例校正
#endif
#endif
}

static void _Delay_Init(void)
{
#if _USE_TIMER != 0
    _Delay_DeInit();
    hTimer = TimCreateTimer(_Delay_Callback, 0, 30, 30, (FPCALLBACK)_Delay_Callback);
    if (hTimer != NULL && TimStartTimer(hTimer))
    {
        _Delay_Test();
    }
#endif
}

static void read_all_keys(void);
#ifdef WIN32
#define _USE_256HZ_DELAY    0   //WIN32只能0
#elif   _USE_DEVICE_TYPE <= 1   //MJ6xxx 或 BBK9288
#define _USE_256HZ_DELAY    1   //6x88可以选0或1
#else
#define _USE_256HZ_DELAY    1
//#define _Delay_Count        600
#endif

void Delay(s16 ms)
{
    _RefreshLcd();
#if _USE_TIMER != 0 || _USE_256HZ_DELAY == 0
    if (!_USE_256HZ_DELAY || !_cpu_keep_mask)
    {
        while (ms-- > 0)
        {
            volatile u32 count = _Delay_Count;
            while (count > 0)
            {
                count--;
            }
        }
        return;
    }
#endif
#ifndef WIN32
    {
        u8 ms0, do_read_key;
        do_read_key = 1;
        ms0 = RTC_6X88_256HZ;
        ms = ms * 32 / 125; //*256 / 1000
        while (ms > 0)
        {
            u8 sub;
            asm("nop"); asm("nop"); asm("nop"); asm("nop");
            asm("nop"); asm("nop"); asm("nop"); asm("nop");
            sub = (u8)(RTC_6X88_256HZ - ms0);
        //#if _USE_DEVICE_TYPE != 2
            if (sub == 0)
            {
                if (do_read_key)
                {
                    do_read_key = 0;
                    read_all_keys();
                }
            }
            else
            {
                do_read_key = 1;
            }
        //#endif
            ms -= sub;
            ms0 += sub;
        }
    }
#endif
}

#define KEY_UP      20  //0x14
#define KEY_DOWN    21  //0x15
#define KEY_RIGHT   22  //0x16
#define KEY_LEFT    23  //0x17
#define KEY_PU      19  //0x13
#define KEY_PD      14  //0x0E
#define KEY_F1      28  //0x1C
#define KEY_F2      29  //0x1D
#define KEY_F3      30  //0x1E
#define KEY_F4      31  //0x1F
#define KEY_ENTER   13  //0x0D
#define KEY_SPACE   32  //0x20
#define KEY_HELP    25  //0x19
#define KEY_ESC     27  //0x1B
#define KEY_IME     18  //0x12 也是CAPS键
#define KEY_SHIFT   26  //0x1A 也是中英数
#define KEY_OFF     0

static u32 key_buf[4], key_buf2[4]; //0~127, buf1作为按下状态, buf2作为inkey状态
#if _USE_DEVICE_TYPE == 0
// MJ6x88
static const u8 key2vkey[2*16] =  //实际键值从0x80开始
{
    //0x80 //目录:F4, 删除:F2
    KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_PU,  KEY_PD, KEY_F4,0,0,KEY_F2,0,0,0,0,0,0,
    //0x90
    0,0,0,0,0,0,0,0,0,0, KEY_HELP, KEY_IME, 0,0,0,0,
};
#elif _USE_DEVICE_TYPE == 1
// BBK9288T
static const u8 key2vkey[128] =
{// 0  1
    0, 27, 
 //  2    3    4    5    6    7    8    9    10   11   12   13   14   15
    '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 0x0, 0x0, 0x0, 0x0,
 // 16 ~ 25, 26~29
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', 0x0, 0x0,  13, 0x0,
 // 30 ~ 38, 39~43
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 0x0, 0x0, 0x0, 0x0, 0x0,
 // 44 ~ 50, 51~57
    'z', 'x', 'c', 'v', 'b', 'n', 'm', 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, ' ',
 // 58, 59:开始->F1, 63:目录->帮助, 64:发音->F2
    0x0,  28, 0x0, 0x0, 0x0,  25,  29, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
 // 72 ~ 85
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
 // 86, 87:帮助, ~99
    0x0,  25, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
 // 100, 103:UP, 104:PU, 105:LEFT, 106:RIGHT, 108:DOWN, 109:PD, 111:删除->SHIFT, 113:ESC
    0x0, 0x0, 0x0,  20,  19,  23,  22, 0x0,  21,  14, 0x0,  26, 0x0, 0x0,
 // 114, 115, 116~118:F2~F4, 120:输入法, ~127
    0x0, 0x0,  29,  30,  31, 0x0,  18, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};
#else
static const u8 key2vkey[128]; //debug: 根据硬件设备扫描码填充
#endif

static u8 _lav_key = 0;
static short _release_key = 0;
#define FIX_LAST_KEY    0
#if FIX_LAST_KEY != 0
static u8 _last_key = 0;
#endif

void _clear_key_buf(void)
{
    int n;
    for (n = 0; n < 4; n++)
    {
        key_buf[n] = 0;
    }
    _lav_key = 0;
    _release_key = 0;
}

static u8 check_release_key(void)
{
    u8 k = 0;
    short ch = 0;
    if (_release_key > 0)
    {
    #if FIX_LAST_KEY != 0
        if (_last_key != 0)
        {
            if (CheckKey(_last_key))
            {
                ch = _last_key;
            }
        }
        if (ch <= 0)
    #endif
        {
            ch = CheckKey(128);
        }
        if (_release_key == ch || _release_key == 128)
        {
            k = ch;
        }
        _release_key = 0;
    }
    return k;
}

#if _USE_DEVICE_TYPE == 1
T_GUI_HWND  hMainWnd;
static u8 shift_lock, shift_key = 'z', rec_shift_key = 'z';
#elif _USE_DEVICE_TYPE == 2
void* hMainWnd;
#endif
//u32 msg_ch;
static void read_all_keys(void)
{
#if _USE_DEVICE_TYPE == 0
    MEvent hEvent;
    static u8 rec_running;
    int n;
    u8 ch;
#ifdef WIN32
    Delay(1);   //PC端不加延迟会死机, 不知道为啥
#endif
    for (n = MsgGetNum(); n > 0; n--)
    {
        MsgGet(&hEvent);
        ch = (u8)hEvent.xParam;
        switch (hEvent.xParam)
        {
            case 16: ch = KEY_SHIFT; break;
            case 515: ch = KEY_F3; break; //发音
            case 517: ch = KEY_F1; break; //字体
            case MJ_VK_ONOFF:
                /*if (_EmuRunning == 2)
                {// 供LavaVM的FileList退出用
                    ch = KEY_ESC;
                }*/
                if (hEvent.dwMsgType == EV_KEY_DOWN)
                {
                    rec_running = _EmuRunning;
                    if (_EmuRunning == 1)
                    {// LavaVM运行中退出
                        _EmuRunning = 0;
                    }
                    /*else if (_EmuRunning == 0xff)
                    {// 非LavaVM环境直接退出, 原本使用看门狗复位
                        lava_exit(0);
                    }*/
                }
                else if (hEvent.dwMsgType == EV_KEY_UP)
                {// 电源键抬起时再退出, 防止回到菜单直接关机
                    //if (_EmuRunning == 0xff || _EmuRunning == 2)
                    if (_EmuRunning == rec_running)
                    {// 非LavaVM环境直接退出, 最新改用longjmp实现
                        lava_exit(0);
                    }
                }
                break;
            default:
                if (hEvent.xParam >= 256)
                {
                    ch = 0;
                }
        }
        if (ch > 0)
        {
            if (ch >= 0x80)
            {
                if (ch >= 0xA0)
                {
                    //ch = 0;
                    return;
                }
                else
                {
                    ch = key2vkey[ch - 0x80];
                }
            }
            if (hEvent.dwMsgType == EV_KEY_DOWN)
            {
                if (_lav_key != ch)
                {
                    _lav_key = ch | 0x80;
                }
                if (ch >= 'A' && ch <= 'Z')
                {
                    ch += 'a' - 'A'; //大写转小写
                }
                key_buf[ch / 32] |= 1ul << (ch & 31);
            }
            else if (hEvent.dwMsgType == EV_KEY_UP)
            {
                if (_lav_key == ch)
                {
                    _lav_key = 0;
                }
                if (ch >= 'A' && ch <= 'Z')
                {
                    ch += 'a' - 'A'; //大写转小写
                }
                key_buf[ch / 32] &= ~(1ul << (ch & 31));
            }
        }
    }
#elif _USE_DEVICE_TYPE == 1
    T_GUI_Msg Msg;
    static u8 rec_running;
    int n;
    u8 ch, is_shift;
    static u8 rec_shift, rec_key = 0;
    static u32 tick = 0;
    //
    if ((u32)((u32)RTC_6X88_TICK() - tick) < 4)
    {
        return;
    }
#if _USE_9288T == 1 && _USE_9288T_IO == 1
    is_shift = !(*(u8*)0x402C4 & 0x10);
#else
    is_shift = 0;
#endif
    while (fnGUI_GetMessage(&Msg, HWND_DESKTOP))
    {
        u16 ch16, msg;
        fnGUI_TranslateMessage(&Msg);
        fnGUI_DispatchMessage(&Msg);
        msg = Msg.message;
        ch16 = LOUHWORD(Msg.wParam);
        if (msg == MSG_TIMEOUT || msg == MSG_TIMER)
        {
            tick = RTC_6X88_TICK();
            break;
        }
        ch = (u8)ch16;
        switch (ch16)
        {
            case 113://发音
                /*if (_EmuRunning == 2)
                {// 供LavaVM的FileList退出用
                    ch = KEY_ESC;
                }*/
                if (msg == MSG_KEYDOWN)
                {
                    rec_running = _EmuRunning;
                    if (_EmuRunning == 1)
                    {// LavaVM运行中退出
                        _EmuRunning = 0;
                    }
                    /*else if (_EmuRunning == 0xff)
                    {// 非LavaVM环境直接退出, 原本使用看门狗复位
                        lava_exit(0);
                    }*/
                }
                else if (msg == MSG_KEYUP)
                {// 电源键抬起时再退出, 防止回到菜单直接关机
                    //if (_EmuRunning == 0xff || _EmuRunning == 2)
                    if (_EmuRunning == rec_running)
                    {// 非LavaVM环境直接退出, 最新改用longjmp实现
                        lava_exit(0);
                    }
                }
                break;
            default:
                if (ch16 >= 256)
                {
                    ch = 0;
                }
        }
        if (ch > 0 && ch < 128)
        {
            ch = key2vkey[ch];
            if (msg == MSG_KEYDOWN)
            {
            #if _USE_9288T == 1 && _USE_9288T_IO == 1
                if (is_shift && ch >= '1' && ch <= '4')
            #else
                if ((is_shift || _EmuRunning == 0xff) && ch >= '1' && ch <= '4')
            #endif
                {
                    ch = ch - '1' + KEY_F1;
                }
                if (_lav_key != ch)
                {
                    _lav_key = ch | 0x80;
                }
                if (ch >= 'A' && ch <= 'Z')
                {
                    ch += 'a' - 'A'; //大写转小写
                }
                key_buf[ch / 32] |= 1ul << (ch & 31);
                //
                if (rec_key == 0)
                {
                    rec_key = ch;
                    if (is_shift && !shift_lock && strchr("aszxuiojkl", ch))
                    {
                        if (shift_key != ch)
                        {
                            key_buf[shift_key / 32] &= ~(1ul << (shift_key & 31));
                            shift_key = ch;
                            rec_shift_key = shift_key;
                        }
                    }
                }
                //break;
            }
            else if (msg == MSG_KEYUP)
            {
                if (ch >= '1' && ch <= '4')
                {
                    u8 _ch = ch - '1' + KEY_F1;
                    if (_lav_key == _ch)
                    {
                        _lav_key = 0;
                    }
                    key_buf[_ch / 32] &= ~(1ul << (_ch & 31));
                    if (rec_key == _ch)
                    {
                        rec_key = 0;
                    }
                }
                //
                if (_lav_key == ch)
                {
                    _lav_key = 0;
                }
                if (ch >= 'A' && ch <= 'Z')
                {
                    ch += 'a' - 'A'; //大写转小写
                }
                key_buf[ch / 32] &= ~(1ul << (ch & 31));
                //
                if (rec_key == ch)
                {
                    rec_key = 0;
                }
                //break;
            }
        }
    }// end while
    if (rec_shift != is_shift)
    {
        rec_shift = is_shift;
        ch = shift_key;
        if (ch)
        {
            if (is_shift)
            {
                if (_lav_key != ch)
                {
                    _lav_key = ch | 0x80;
                }
                key_buf[ch / 32] |= 1ul << (ch & 31);
            }
            else
            {
                if (_lav_key == ch)
                {
                    _lav_key = 0;
                }
                key_buf[ch / 32] &= ~(1ul << (ch & 31));
            }
        }
    }
    //
#if _USE_9288T == 1 && _USE_9288T_IO == 1
    #define CHECK_KEY(k)    (key_buf[(k) / 32] & (1ul << ((k) & 31)))
    if (CHECK_KEY(KEY_UP) || CHECK_KEY(KEY_LEFT))
    {
        if (*(u8*)0x402d1 & 0x20)
        {
            key_buf[KEY_UP / 32] &= ~(1ul << (KEY_UP & 31));
        }
        else
        {
            key_buf[KEY_UP / 32] |= 1ul << (KEY_UP & 31);
        }
        if (*(u8*)0x402d1 & 0x10)
        {
            key_buf[KEY_LEFT / 32] &= ~(1ul << (KEY_LEFT & 31));
        }
        else
        {
            key_buf[KEY_LEFT / 32] |= 1ul << (KEY_LEFT & 31);
        }
    }
    if (CHECK_KEY(KEY_DOWN) || CHECK_KEY(KEY_RIGHT) || CHECK_KEY(KEY_PD))
    {
        if (*(u8*)0x402d1 & 0x10)
        {
            key_buf[KEY_DOWN / 32] &= ~(1ul << (KEY_DOWN & 31));
        }
        else
        {
            key_buf[KEY_DOWN / 32] |= 1ul << (KEY_DOWN & 31);
        }
        if (*(u8*)0x402d1 & 0x80)
        {
            key_buf[KEY_RIGHT / 32] &= ~(1ul << (KEY_RIGHT & 31));
        }
        else
        {
            key_buf[KEY_RIGHT / 32] |= 1ul << (KEY_RIGHT & 31);
        }
        if (*(u8*)0x402d1 & 0x20)
        {
            key_buf[KEY_PD / 32] &= ~(1ul << (KEY_PD & 31));
        }
        else
        {
            key_buf[KEY_PD / 32] |= 1ul << (KEY_PD & 31);
        }
    }
#endif
#elif _USE_DEVICE_TYPE == 2 //NP9588
    static u8 is_press = 0;
    static u16 kio_rec;
    static u16 kio;
    u8 ch, maybe_msg;
    MSG msg;
    kio_rec = kio;
    kio = (*(u8*)0x402C1 << 8 | *(u8*)0x402D1) & 0x0ff8;
    //
    maybe_msg = 0;
    if (is_press == 0)
    {
        if (kio != 0x0ff8)
        {//无按键标识->有键按下
            maybe_msg = 1;
        }
    }
    else
    {
        if (kio == 0x0ff8)
        {//有按键标识->按键抬起
            maybe_msg = 2;
        }
        /*else if (kio != kio_rec)
        {//有按键标识->别的按键按下
            maybe_msg = 1;
        }*/
    }
    if (maybe_msg == 0)
    {
        return;
    }
    //
    while (GetMsg(&msg))
    {
        DispatchMsg(msg.win, &msg);
        if (msg.id == MSG_ID_KEY || msg.id == MSG_ID_KEY + 1)
        {
            ch = 0;
            if (msg.param < 128)
            {
                switch (msg.param)
                {
                    case 0x09: ch = '.'; break;
                    case 0x10: ch = KEY_SHIFT; break;
                    case 0x11: ch = KEY_IME; break;
                    default: ch = (u8)msg.param;
                }
            }
            else switch (msg.param)
            {
                case 0xA1: ch = KEY_PU; break;
                case 0xA2: ch = KEY_PD; break;
                case 0xA5: ch = KEY_LEFT; break;
                case 0xA6: ch = KEY_UP; break;
                case 0xA7: ch = KEY_RIGHT; break;
                case 0xA8: ch = KEY_DOWN; break;
                case 0xAE: ch = KEY_F2; break;
                case 0xF0: ch = KEY_F1; break;
                case 0xF1: ch = KEY_F2; break;
                case 0xF2: ch = KEY_F3; break;
                case 0xF3: ch = KEY_F4; break;
                case 0xF8:
                case 0xFB: ch = KEY_HELP; break;
                default: //ch = ' ';//debug:
            }
            //msg_ch = msg.param;
            if (msg.id == MSG_ID_KEY)
            {// msg = KEY DOWN
                is_press = 1;
                if (ch > 0 && ch < 128)
                {
                    if (_lav_key != ch)
                    {
                        _lav_key = ch | 0x80;
                    }
                    if (ch >= 'A' && ch <= 'Z')
                    {
                        ch += 'a' - 'A'; //大写转小写
                    }
                    key_buf[ch / 32] |= 1ul << (ch & 31);
                }
                if (maybe_msg == 1)
                {
                    break;
                }
            }
            else
            {// msg = KEY UP
                is_press = 0;
                if (ch > 0 && ch < 128)
                {
                    if (_lav_key == ch)
                    {
                        _lav_key = 0;
                    }
                    if (ch >= 'A' && ch <= 'Z')
                    {
                        ch += 'a' - 'A'; //大写转小写
                    }
                    key_buf[ch / 32] &= ~(1ul << (ch & 31));
                }
                else if (msg.param == 0)
                {
                    _lav_key = 0;
                    key_buf[0] = key_buf[1] = key_buf[2] = key_buf[3] = 0;
                }
                if (maybe_msg == 2)
                {
                    break;
                }
            }
        }
        else if (msg.id == MSG_ID_PAINT)
        {
            _force_graph_mode = 1;
            SetLookupTable();
            SetGraphMode(_lava_graph_mode);
            clip_lcd_x0 = 0;
            clip_lcd_y0 = 0;
            clip_lcd_x1 = _lcd_w;
            clip_lcd_y1 = _lcd_h;
            need_update_lcd = 2;
            Refresh();
        }
        else if (msg.id == MSG_ID_DESTROY)
        {
            lava_exit(0);
        }
    }
#endif
}

static void clear_kbd_queue(void)
{// 释放Inkey需要的队列
    read_all_keys();
}

void ReleaseKey(u8 key)
{
    _release_key = (u16)(u8)key;
    clear_kbd_queue();
}

short CheckKey(char key)
{
    int n, b, m;
    _RefreshLcd();
    read_all_keys();
    if (key < 128)
    {
        return (key_buf[key / 32] & (1ul << (key & 31))) ? -1 : 0;
    }
    for (n = 0; n < 4; n++)
    {
        u8* tkey = (u8*)&key_buf[n];
        if (!*(u32*)tkey) continue;
        for (b = 0; b < 4; b++)
        {
            u8 ch = *tkey++;
            if (!ch) continue;
            for (m = 0; m < 8; m++)
            {
                if (ch & 0x01)
                {
                    return n * 32 + b * 8 + m;
                }
                ch >>= 1;
            }
        }
    }
    return 0;
}

u8 Inkey(void)
{
    u8 k = check_release_key(); //0;
    _RefreshLcd();
    if (k == 0)
    {// 按键队列
        read_all_keys();
        if (_lav_key & 0x80)
        {
            _lav_key &= 0x7f;
            k = _lav_key;
        }
        if (k != 0)
        {
        #if FIX_LAST_KEY != 0
            _last_key = k;
        #endif
        }
    }
    return k;
}

char lava_getchar(void)
{
    u8 k;
    _RefreshLcd();
    k = check_release_key();
    if (k == 0)
    {
        while ((k = Inkey()) == 0)
        {
            Delay(1);
            if (_EmuRunning == 0)
            {
                break;
            }
        }
        //k = _convert_key(ngetchx());
    #if FIX_LAST_KEY != 0
        _last_key = k;
    #endif
        clear_kbd_queue();
    }
    return k;
}

short lava_isprint(u8 c)
{
    return c>=32 && c<=126;
}

long lava_GetTickCount(void)
{
    _RefreshLcd();
#ifdef WIN32
    return (u32)(_System_Tick * 15);
#else
    //if (_cpu_type == _CPU_6X88) //6000的RTC完全一样
    {
        return RTC_6X88_TICK();
    }
    //return (u32)(_System_Tick * 8);
#endif
}

u8 Getms(void)
{
#if _USE_DEVICE_TYPE == 2
    static u8 ms0;
    if (ms0 != RTC_6X88_256HZ)
    {
        ms0 = RTC_6X88_256HZ;
        read_all_keys();
    }
#endif
    _RefreshLcd();
#ifdef WIN32
    return _System_Tick * 15;   //PC机1秒17个tick,即55.82ms, tick * 256 / (1000 / 58.82ms) = tick * 15.06
#else
    //SysWatchClear();
    //if (_cpu_type == _CPU_6X88) //6000的RTC完全一样
    {
        return RTC_6X88_256HZ;
    }
    //return _System_Tick * 8;    //实机1秒32个tick,即31.25ms, tick * 256 / (1000 / 31.25ms) => tick * 8
#endif
}

char *_lava_pac_name = NULL;
FILE_P pac_open(const char* pac_name, const char* fn, u32* base, u32* length, int find_ext)
{
    int n, count, len;
    u32 size;
    u8 buf[64];
    FILE_P fp;
    fp = fopen_rb(pac_name);
    if ((long)fp <= (long)FOPEN_ERROR)
        goto _ERROR;
    if (18 != fread(buf, 1, 18, fp))
        goto _ERROR;
    buf[4] = 0;
    if (strcmp(buf, "PAC ") != 0)
        goto _ERROR;
    count = buf[16] | buf[17] << 8;
    if (count == 0)
        goto _ERROR;
    if (*fn == '/')
    {
        fn++;
    }
    for (n = 0; n < count; n++)
    {
        if (64 != fread(buf, 1, 64, fp) || buf[3] != 0 || buf[63] != 0)
            goto _ERROR;
        size = buf[0] | buf[1] << 8 | buf[2] << 16;
        len = find_ext ? strlen(&buf[4]) : 4;
        if (strcmp(fn, &buf[len]) == 0)
        {
            break;
        }
        if (fseek(fp, size, SEEK_CUR) < 0)
            goto _ERROR;
    }
    if (n != count)
    {// 提前退出代表找到文件
        *base = ftell(fp);
        *length = size;
        return fp;
    }
_ERROR:
    if (fp)
    {
        fclose(fp);
    }
    return FOPEN_ERROR;
}

long pac_read(u8* buf, long size, long n, FILE_P fp)
{
    return fread(buf, size, n, fp);
}

void pac_close(FILE_P fp)
{
    fclose(fp);
}

u8 lava_fopen(const u8* fpath, const u8* fmode)
{
    FCACHE_T* fc;
    FILE_P fp;
    int n, m;
    u8 fm;      //打开模式
#if _USE_DEVICE_TYPE == 0   //MJ6x88
    u8 fm_mj;
#endif
#if _USE_SOUND != 0
    u8 is_snd;
#endif
    u8* fe;
    // 构建文件路径
#if _USE_DEVICE_TYPE == 2   //NP9588
    u8 fn[256];
    {
        const u8* src = fpath;
        u8* efn = fn;
        u8* sfn = fn;
        u8* pfn = fn;
        u8 ch = *fpath;
        n = 0;
        if (ch == '/' || ch == '\\')
        {
            n = sizeof(_LAVA_ROOT) - 1;
            memcpy(fn, _LAVA_ROOT, n);
            src++;
        }
        else
        {
            n = strlen(_lava_path);
            memcpy(fn, _lava_path, n);
        }
        for (pfn += n; n < sizeof(fn) - 1; n++)
        {
            ch = *src++;
            if (ch == 0) break;
            if (ch == '/')
            {
                ch = '\\';
                sfn = pfn + 1;
            }
            if (ch == '.')
            {
                efn = pfn;
            }
            *pfn++ = ch;
        }
        *pfn = 0;
        if (efn < sfn) efn = pfn;
        if (efn - sfn > 8)
        {
            sfn[6] = '~';
            sfn[7] = '1';
            strcpy(&sfn[8], efn);
        }
    }
#else
    u8* fn;
    fn = (u8*)fpath;
#endif
    // 获取文件指针空位
    for (m = 0; m < FILES_MAX; m++)
    {
        if ((long)_fp[m] == 0)
        {
            break;
        }
    }
    if (m >= FILES_MAX)
    {
        return 0;
    }
    // 获取mode
    #define _FMODE_R    1
    #define _FMODE_W    2
    #define _FMODE_A    4
    #define _FMODE_X    8
    fm = 0;
    n = 0;
    while (fmode[n] != 0)
    {
        switch (tolower(fmode[n++]))
        {
            case 'r': fm |= _FMODE_R; break;
            case 'w': fm |= _FMODE_W; break;
            case 'a': fm |= _FMODE_A; break;
            case '+': fm |= _FMODE_X; break;
        }
    }
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    if (fm & _FMODE_A)
    {// a, a+
        fm_mj = FILEMODE_APPEND;       //附加数据方式打开
    }
    else if (fm & _FMODE_W)
    {// w, w+(允许读, 这里一律允许读)
        fm_mj = FILEMODE_CREATEWRITE;  //若文件不存在则先创建再以读写方式打开
    }
    else if (fm & _FMODE_R)
    {// r, r+
        if (fm & _FMODE_X)
        {
            fm_mj = FILEMODE_READWRITE;
        }
        else
        {
            fm_mj = FILEMODE_READONLY;
        }
    }
    else
    {
        fm_mj = 0;
    }
#endif
    //
    fe = strrchr(fn, '.');
#if _USE_SOUND != 0
    is_snd = 0;
    if (fe != NULL)
    {
        if (tolower(fe[1]) == 'v' && tolower(fe[2]) == 'n' && tolower(fe[3]) == 't')
        {
            fe[1] = 'm'; fe[2] = 'p'; fe[3] = '3';
            is_snd = 1;
        }
        else if (tolower(fe[1]) == 'm' && tolower(fe[2]) == 'p' && tolower(fe[3]) == '3')
        {
            is_snd = 2;
        }
    }
#endif
    //  打开文件
    _cpu_1x();
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    fp = FileOpen(fn, fm_mj);
#else
    fp = fopen(fn, fmode);
#endif
    _fbase[m] = 0;
    if ((long)fp <= (long)FOPEN_ERROR && _lava_pac_name != NULL && fm == _FMODE_R) //r, rb
    {
        u32 base = 0, length = 0;
        fp = pac_open(_lava_pac_name, fpath, &base, &length, 0);  //返回偏移的基址
        if (fp != FOPEN_ERROR)
        {
            _fbase[m] = base;
            _flen[m] = length;
        }
    }
    _cpu_2x();
    //
#if _USE_SOUND != 0
    if (is_snd == 1)
    {// hack .vnt -> .mp3
        fe[1] = 'v'; fe[2] = 'n'; fe[3] = 't';
    }
#endif
    //
    if ((long)fp <= (long)FOPEN_ERROR)
    {
        return 0;
    }
    //
    if (_fbase[m] == 0)
    {
        _flen[m] = flength(fp);
    }
    //
    fc = &_fcache[m];
    if (fm == _FMODE_R || fm == _FMODE_W || fm == (_FMODE_W|_FMODE_X))
    {
        fc->mode = fm & (_FMODE_R | _FMODE_W);
        fc->flush_len = 0;
        fc->flen = _flen[m];
        fc->fpos = 0;
        fc->cpos = 0;
        fc->is_ramfile = (fe && strcmp(fe - 4, "_scr.tmp") == 0) ? 1 : 0;
        memset(fc->faddr, 0xff, sizeof(fc->faddr));
    }
    else
    {
        fc->fpos = -1;
        fc->mode = 0;
    }
    //
#if _USE_SOUND != 0
    if (_IS_6388() && _lava_graph_mode > 1)
    {
        //无计可施, 声音API和灰度模式显缓冲突
    }
    else if (is_snd && _lava_snd_fid == 0)
    {
        /*if (_lava_snd != 0)
        {
            VoiceStop(_lava_snd);
            VoiceClose(_lava_snd);
            _lava_snd = 0;
            _cpu_keep_mask &= ~BIT(0);
            if (_IS_6388())
            {
                _cpu_init();
            }
            _cpu_2x();
        }*/
        //
        {
            int len;
            len = fe - fn;
            memcpy(_lava_snd_fname, fn, len);
            memcpy(_lava_snd_fname + len, ".mp3", 5);
            _lava_snd_fid = m + 1;
        }
    }
#endif
    //
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    _fp[m] = fp + 1;        //名人的FileOpen返回值从0开始
#else
    _fp[m] = fp;
#endif
    return m + 1;
}

long lava_fseek(u8 fid, long offset, u8 base)
{
    FCACHE_T* fc;
    FILE_P fp;
    if (--fid >= FILES_MAX || (fp = _fp[fid]) == 0) return -1;
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    fp--;
#endif
    //
    fc = &_fcache[fid];
    if (fc->fpos >= 0)
    {
        switch (base)
        {
            case SEEK_SET:
                offset = offset < fc->flen ? offset : -1;
                break;
            case SEEK_CUR:
                offset = fc->fpos + offset < fc->flen ? fc->fpos + offset : -1;
                break;
            case SEEK_END:
                //offset = fc->flen - offset >= 0 ? fc->flen - offset : -1; //有bug, SEEK_END应该是向后+ offset
                offset = (offset <= 0 && fc->flen + offset >= 0) ? fc->flen + offset : -1;
                break;
        }
        if (offset >= 0)
        {
            fc->fpos = offset;
            //
        #if _USE_SOUND != 0
            if (_lava_snd_fid == fid + 1)
            {
                if (_lava_snd && offset >= 2)
                {// VNT播放位置从2开始
                    System.SndSetPlay((u32)(offset - 2) >> 1);
                }
            }
        #endif
        }
        return offset;
    }
    _cpu_1x();
    if (fseek(fp, _fbase[fid] + offset, base) >= 0)   //debug: FileSeek的返回值是否是offset未验证
    {// 定位成功
        offset = ftell(fp) - _fbase[fid];
    }
    else
    {// 定位失败
        offset = -1;
    }
    _cpu_2x();
    return offset;
}

void lava_rewind(u8 fid)
{
    FCACHE_T* fc;
    FILE_P fp;
    if (--fid >= FILES_MAX || (fp = _fp[fid]) == 0) return;
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    fp--;
#endif
    //
    fc = &_fcache[fid];
    if (fc->fpos >= 0)
    {
        fc->fpos = 0;
        return;
    }
    //
    _cpu_1x();
    fseek(fp, _fbase[fid], SEEK_SET);
    _cpu_2x();
}


long lava_fread(void* src, short size, long n, u8 fid)
{
    FCACHE_T* fc;
    FILE_P fp;
    size = 1;   //lava的size强制为1
    if (--fid >= FILES_MAX || (fp = _fp[fid]) == 0/* || _fm[fid] == FM_WRITE*/) return 0;   //fread失败返回0
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    fp--;
#endif
    n *= size;
    //
    fc = &_fcache[fid];
    if (fc->mode == _FMODE_R)
    {
        s32 m;
        if (n > fc->flen - fc->fpos)
        {
            n = fc->flen - fc->fpos;
        }
        m = n;
        while (m > 0)
        {
            u32 addr0 = fc->fpos & ~(FCACHE_SIZE - 1);
            long rsize = addr0 + FCACHE_SIZE - fc->fpos;
            int i;
            for (i = 0; i < FCACHE_MAX; i++)
            {
                if (addr0 == fc->faddr[i])
                {
                    //printf("cache:%d\n", fc->cpos);
                    break;
                }
            }
            if (i == FCACHE_MAX)
            {// 未缓存过
                //printf("cache:%d\n", fc->cpos);
                i = fc->cpos;
                if (++fc->cpos >= FCACHE_MAX)
                {
                    fc->cpos = 0;
                }
                _cpu_1x();
                fseek(fp, _fbase[fid] + addr0, SEEK_SET);
                fread(fc->fbuf[i], 1, FCACHE_SIZE, fp);
                _cpu_2x();
                fc->faddr[i] = addr0;
            }
            //else//不需要else
            {// 缓存命中
                long size = m <= rsize ? m : rsize;
                memcpy(src, fc->fbuf[i] + (fc->fpos - addr0), size);
                //
            #if _USE_SOUND != 0
                if (_lava_snd_fid == fid + 1 && fc->fpos == 0)
                {
                    ((u8*)src)[0] = 7;  //伪装VNT文件头[0]
                    ((u8*)src)[1] = 128;//伪装VNT文件头[1]
                }
            #endif
                //
                (u8*)src += size;
                fc->fpos += size;
                m -= size;
            }
        }
        return n;
    }
    //
    if (fc->mode == _FMODE_W)
    {
        s32 m;
        if (n > fc->flen - fc->fpos)
        {
            n = fc->flen - fc->fpos;
        }
        m = n;
        if (m > 0)
        {
            long rsize = sizeof(fc->fbuf) - fc->fpos;
            if (rsize > 0)
            {
                long size = m <= rsize ? m : rsize;
                memcpy(src, fc->fbuf[0] + fc->fpos, size);
                (u8*)src += size;
                fc->fpos += size;
                m -= size;
            }
            if (m > 0)
            {
                _cpu_1x();
                fseek(fp, _fbase[fid] + fc->fpos, SEEK_SET);
                fread(src, 1, m, fp);
                _cpu_2x();
                fc->fpos += m;
            }
        }
        return n;
    }
    //
    _cpu_1x();
    n = fread(src, 1, n, fp);
    _cpu_2x();
    return n;
}

long lava_fwrite(void* src, short size, long n, u8 fid)
{
    FCACHE_T* fc;
    FILE_P fp;
    size = 1;   //lava的size强制为1
    if (--fid >= FILES_MAX || (fp = _fp[fid]) == 0/* || _fm[fid] == FM_READ*/) return 0;    //fwrite失败返回0
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    fp--;
#endif
    n *= size;
    //
    fc = &_fcache[fid];
    if (fc->mode == _FMODE_W)
    {
        s32 m;
        m = n;
        n = 0;
        if (m > 0)
        {
            long rsize = sizeof(fc->fbuf) - fc->fpos;
            if (rsize > 0)
            {
                long size = m <= rsize ? m : rsize;
                if (fc->flush_len < fc->fpos + size)
                {
                    fc->flush_len = fc->fpos + size;
                }
                memcpy(fc->fbuf[0] + fc->fpos, src, size);
                (u8*)src += size;
                fc->fpos += size;
                if (fc->flen < fc->fpos + size)
                {
                    fc->flen = fc->fpos + size;
                }
                m -= size;
                n += size;
            }
            if (m > 0)
            {
                _cpu_1x();
                if (fc->flush_len > 0)
                {
                    fseek(fp, 0, SEEK_SET);
                    fwrite(fc->fbuf[0], 1, fc->flush_len, fp);
                    fc->flush_len = 0;
                }
                fseek(fp, fc->fpos, SEEK_SET);
                m = fwrite(src, 1, m, fp);
                _cpu_2x();
                fc->fpos += m;
                fc->flen += m;
                n += m;
            }
        }
        return n;
    }
    //
    _cpu_1x();
    n = fwrite(src, 1, n, fp);
    _cpu_2x();
    return n;
}

short lava_getc(u8 fid)
{
    char src[1];
    return lava_fread(src, 1, 1, fid) == 1 ? src[0] : -1;
}

short lava_putc(u8 ch, u8 fid)
{
    char src[1];
    src[0] = ch;
    return lava_fwrite(src, 1, 1, fid) == 1 ? src[0] : -1;
}

long lava_ftell(u8 fid)
{
    FCACHE_T* fc;
    FILE_P fp;
    long n;
    if (--fid >= FILES_MAX || (fp = _fp[fid]) == 0) return -1;
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    fp--;
#endif
    //
    fc = &_fcache[fid];
    if (fc->fpos >= 0)
    {
    #if _USE_SOUND != 0
        if (_lava_snd_fid == fid + 1)
        {
            if (fc->fpos == _flen[fid]/*FileLength(fp)*/)
            {
            #if _USE_DEVICE_TYPE == 0   //MJ6x88
                MVoicePlayParam v;
                if (_lava_snd && VoiceGetParam(_lava_snd, &v))
                {
                    return fc->fpos - v.dwHeadLength + 2;   //hack VNT文件长度
                }
            #endif
            }
        }
    #endif
        return fc->fpos;
    }
    //
    _cpu_1x();
    n = ftell(fp) - _fbase[n];
    //debug: 未处理音频长度patch
    _cpu_2x();
    return n;
}

short lava_feof(u8 fid)
{
    FCACHE_T* fc;
    FILE_P fp;
    short n;
    if (--fid >= FILES_MAX || (fp = _fp[fid]) == 0) return -1;
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    fp--;
#endif
    //
    fc = &_fcache[fid];
    if (fc->fpos >= 0)
    {
        return fc->fpos >= fc->flen ? -1 : 0;
    }
    //
    _cpu_1x();
    n = (ftell(fp) >= (u32)(_fbase[fid] + _flen[fid])) ? -1 : 0; //遇文件结束符返回非0值，否则返回0
    _cpu_2x();
    return n;
}

void lava_fclose(u8 fid)
{
    FCACHE_T* fc;
    FILE_P fp;
    if (--fid >= FILES_MAX || (fp = _fp[fid]) == 0) return;
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    fp--;
#endif
#if _USE_SOUND != 0
    if (_lava_snd_fid == fid + 1)
    {
        _lava_snd_fid = 0;
    }
#endif
    //
    _cpu_1x();
    //
    fc = &_fcache[fid];
    if (fc->mode == _FMODE_W)
    {
        if (fc->flush_len > 0)
        {
            if (!fc->is_ramfile)
            {
                fseek(fp, 0, SEEK_SET);
                fwrite(fc->fbuf[0], 1, fc->flush_len, fp);
            }
            fc->flush_len = 0;
        }
    }
    //
    fclose(fp);
    _fp[fid] = (FILE_P)NULL;
    _cpu_2x();
}

void lava_memset(void* dst, u8 ch, long len)
{
    while (--len >= 0)
    {
        *(u8*)dst++ = ch;
    }
}

/*void lava_memcpy(void* dst, const void* src, long len)
{
    int n;
    while (--len >= 0)
    {
        *(u8*)dst++ = *(u8*)src++;
    }
}*/

#if _USE_DEVICE_TYPE >= 2
static int _convert_path(char* dst, const char* src, int max_len)
{
    int len = 0;
    if (*src == '/' || *src == '\\')
    {
        len = sizeof(_LAVA_ROOT) - 1;
        memcpy(dst, _LAVA_ROOT, len);
        src++;
    }
    else
    {
        len = strlen(_lava_path);
        memcpy(dst, _lava_path, len);
    }
    max_len--;
    for (; len < max_len; len++)
    {
        u8 ch = *src++;
        if (ch == 0) break;
        if (ch == '/') ch = '\\';
        dst[len] = ch;
    }
    dst[len] = 0;
    return len;
}
#endif

short MakeDir(const u8* path)
{// 名人不加A:/前缀处理也可以使用
    short n = 0;
    _cpu_1x();
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    if (FileMakeDir((u8*)path) == 0) n = -1;    //成功返回非0, 失败返回0
#elif _USE_DEVICE_TYPE == 1 //BBK9288
    if (fs_mkdir(path) == 0) n = -1             //成功返回非0, 失败返回0//debug:待测试返回值
#elif _USE_DEVICE_TYPE == 2
    {
        char dir[sizeof(_lava_path)];
        _convert_path(dir, path, sizeof(dir));
        fsdmake(dir);
    }
#endif
    _cpu_2x();
    return n;
}

short DeleteFile(const u8* name)
{// 名人不加A:/前缀处理也可以使用
    short n = 0;
    _cpu_1x();
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    if (FileDelete((u8*)name) == 0) n = -1;     //成功返回非0, 失败返回0
#elif _USE_DEVICE_TYPE == 1 //BBK9288
    if (fs_remove(name) == 0) n = -1;                //成功返回非0, 失败返回0
#elif _USE_DEVICE_TYPE == 2
    {
        char fpath[256];
        _convert_path(fpath, name, sizeof(fpath));
        fsfremove(fpath);
    }
#endif
    _cpu_2x();
    return n;
}

short ChDir(const u8* path)
{// 名人不加A:/前缀处理也可以使用
    short n = 0;
    _cpu_1x();
#if _USE_DEVICE_TYPE == 0   //MJ6xxx
    if (FileSetCurrentDir((u8*)path) == 0) n = -1;  //成功返回非0, 失败返回0
#elif _USE_DEVICE_TYPE == 1 //BBK9288
    if (path)
    {
        int i;
        char dir[128];
        for (i = 0; i < sizeof(dir) - 2; i++)
        {
            u8 ch = *path++;
            if (ch == 0) break;
            if (ch == '/') ch = '\\';
            dir[i] = ch;
        }
        dir[i] = 0;
        if (fs_chdir(dir) == 0) n = -1;                //成功返回非0, 失败返回0
    }
#else
    if (path)
    {
        int i;
        int len;
        char* pdir;
        char dir[sizeof(_lava_path)];
        pdir = NULL;
        if (path[0] == '.' && path[1] == '.' && path[2] == 0)
        {
            char* last_p = NULL;
            char* p;
            p = _lava_path;
            while ((p = strchr(p, '\\')) != NULL)
            {
                if (*++p == 0)
                {
                    break;
                }
                last_p = p;
            }
            if (last_p)
            {
                *last_p = 0;
                n = -1;
                pdir = _lava_path;
                //goto CHECK_DIR; //需要实际变更目录
            }
            goto RETURN;    //已经到顶, 无目录可返回
        }
        /*if (path[1] == 0 && (path[0] == '/' || path[0] == '\\'))
        {
            strcpy(_lava_path, _LAVA_ROOT);
            n = -1;
            pdir = _lava_path;
            goto CHECK_DIR; //需要实际变更目录
            //goto RETURN;    //根目录不用测试, 必须成功
        }*/
        len = 0;
        if (path[0] == '/' || path[0] == '\\')
        {
            if (path[1] == 0)
            {
                strcpy(_lava_path, _LAVA_ROOT);
                n = -1;
                pdir = _lava_path;
                //goto CHECK_DIR; //需要实际变更目录
                goto RETURN;    //根目录不用测试, 必须成功
            }
            len = sizeof(_LAVA_ROOT) - 1;
            memcpy(dir, _LAVA_ROOT, len);
            path++;
        }
        else
        {
            len = strlen(_lava_path);
            memcpy(dir, _lava_path, len);
        }
        for (i = len; i < sizeof(dir) - 2; i++)
        {
            u8 ch = *path++;
            if (ch == 0) break;
            if (ch == '/') ch = '\\';
            dir[i] = ch;
        }
        //i = _convert_path(dir, path, sizeof(dir) - 1);
        if (i > 0 && dir[i - 1] != '\\')
        {
            dir[i++] = '\\';
        }
        dir[i] = 0;
        pdir = dir;
    CHECK_DIR:
    #if _USE_DEVICE_TYPE == 2   //NP9588
        {
            int fd;
            fd = fsdopen(pdir);
            if (fd)
            {
                fsdclose(fd);
                if (n != -1)
                {
                    n = -1;
                    //strcpy(_lava_path, dir);
                    memcpy(_lava_path, dir, i + 1);
                }
            }
        }
    #endif
    }
#endif
RETURN:
    _cpu_2x();
    return n;
}

static u8 GetWeek(u16 year, u8 month, u8 day)
{
    u8 yll = year % 100;
    year /= 100;
    return ((year & 3) * 5 + yll + (yll >>2 ) + (13 * month + 8) / 5 + day) % 7;
}

void GetTime(struct TIME* time)
{
    _RefreshLcd();
#ifndef WIN32
    {
        static u16 _rtc_days = 0xffff;
        if (_rtc_days == RTC_6X88_DAYS)
        {
            u32 rtc = RTC_6X88_DHMS;
            time->year  = _time.year;
            time->month = _time.month;
            time->day   = _time.day;
            time->hour   = ((u8*)&rtc)[2];
            time->minute = ((u8*)&rtc)[1];
            time->second = ((u8*)&rtc)[0];
            time->week = _time.week;
            return;
        }
        _rtc_days = RTC_6X88_DAYS;
    }
#endif
    {
    #if _USE_DEVICE_TYPE == 0
        DateType dt;
        TimeType tm;
        _cpu_1x();
        TimGetDate(&dt);
        TimGetTime(&tm);
        _cpu_2x();
        time->week = GetWeek(dt.dateYear, dt.dateMonth, dt.dateDay);
        time->year = dt.dateYear;
        time->month = dt.dateMonth;
        time->day = dt.dateDay;
        time->hour = tm.hours;
        time->minute = tm.minutes;
        time->second = tm.seconds;
    #elif _USE_DEVICE_TYPE == 1
        TimeInfo tm;
        DateInfo dt;
        _cpu_1x();
     #if 0//debug: 会导出软件退出后主界面错乱BUG
        fnGUI_GetCurrDateTime(&tm, &dt);
     #else
        {
            u32 rtc = RTC_6X88_DHMS;
            dt.year = 2023;
            dt.month = 9;
            dt.day = 27;
            tm.hour   = ((u8*)&rtc)[2];
            tm.minute = ((u8*)&rtc)[1];
            tm.second = ((u8*)&rtc)[0];
        }
     #endif
        _cpu_2x();
        time->week = GetWeek(dt.year, dt.month, dt.day);
        time->year = dt.year;
        time->month = dt.month;
        time->day = dt.day;
        time->hour = tm.hour;
        time->minute = tm.minute;
        time->second = tm.second;
    #endif
    }
}

// time->year是小端, 需要转成TI API需要的大端
void SetTime(struct TIME* time)
{
#if _USE_DEVICE_TYPE == 0
    DateType dt;
    TimeType tm;
    dt.dateYear = time->year;
    dt.dateMonth = time->month;
    dt.dateDay = time->day;
    tm.hours = time->hour;
    tm.minutes = time->minute;
    tm.seconds = time->second;
    _cpu_1x();
    TimSetDate(&dt);
    TimSetTime(&tm);
    _cpu_2x();
#elif _USE_DEVICE_TYPE == 1
    TimeInfo tm;
    DateInfo dt;
    dt.year = time->year;
    dt.month = time->month;
    dt.day = time->day;
    tm.hour = time->hour;
    tm.minute = time->minute;
    tm.second = time->second;
    _cpu_1x();
    //fnGUI_SetCurrDateTime(tm, dt);//debug: 会导出软件退出后主界面错乱BUG
    _cpu_2x();
#endif
}

void SetScreen(u8 font_mode)
{
    //ClearScreen();  //清屏只针对printf 的text buffer
    //Refresh();
    _lava_printf_cls = 1;
    locate_x = 0;
    locate_y = 0;
    if (font_mode == FONT_LARGE)
    {
        pfont_w = 8; pfont_h = 16, pfont_size = DRAW_FONT_L;
        //FontSetSys(F_8x10); //TI89 API
    }
    else
    if (font_mode == FONT_SMALL)
    {
        pfont_w = 6; pfont_h = 12, pfont_size = 0;
        //FontSetSys(F_6x8);  //TI89 API
    }
}

void Locate(short y, short x)
{
    locate_y = pfont_h * y;
    locate_x = pfont_w * x;
}

void lava_printf(const u8* fmt, ...)
{
    int len;
    u8 buf[256];
    va_list args;
    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    is_printf = 1/*TRUE*/;
    if (_lava_printf_cls == 1)
    {
        Clear_LCD_MEM();
        _lava_printf_cls = 2;
    }
    TextOut(locate_x, locate_y, buf, DRAW_SCREEN|pfont_size);
    is_printf = 0/*FALSE*/;
}

#if _USE_DEVICE_TYPE == 0   //MJ6x88
#define _DIR_FILTER             "*.*"
#elif _USE_DEVICE_TYPE == 1 //BBK9288
static u8 _find_dir = 0;
typedef struct ffblk            DSTAT;
#define FileGetFirst(ptr, path) fs_findfirst(path, DA_HIDDEN | DA_SYSTEM | DA_DIR, ptr)
#define FileGetFirst2(ptr, path) fs_findfirst(path, DA_HIDDEN | DA_SYSTEM, ptr)
#define FileGetNext             fs_findnext
#define FileDone                fs_findclose
#define sfname                  ff_name
#define lfname                  ff_name
#define fattribute              ff_attrib
#define ADIRENT                 DA_DIR
#define fcrdate                 ff_fdate
#define fcrtime                 ff_ftime
#define _DIR_FILTER             "*.*"
#elif _USE_DEVICE_TYPE == 2 //NP9588
typedef struct
{
    u8  ff_name[128];       // found file name
    u32 fattribute;         // attribute found(offset=0x12)
    u16 fcrtime;            // file time
    u16 fcrdate;            // file date
    int fd;
} DSTAT;
static int FileGetFirst(DSTAT* pd, const char* path)
{
    if (pd == NULL) return -1;
    pd->fd = fsdopen(path);
    if (pd->fd != 0 && fsdread(pd->fd, pd->ff_name))
    {
        pd->fattribute = ((u8*)pd)[0x12];
        return 0;
    }
    return -1;
}
//#define FileGetFirst(pd, path)  (!(pd->fd = fsdopen(path)))     //成功返回0, 不成功返回非0
//#define FileGetNext(pd)         (!fsdread(pd->fd, (char*)pd))   //成功返回0, 不成功返回非0
static int FileGetNext(DSTAT* pd)
{
    if (pd == NULL) return -1;
    if (fsdread(pd->fd, pd->ff_name))
    {
        pd->fattribute = ((u8*)pd)[0x12];
        return 0;
    }
    return -1;
}
#define FileDone(pd)            fsdclose(pd->fd)
#define sfname                  ff_name
#define lfname                  ff_name
#define ADIRENT                 0x10
#define _DIR_FILTER             _lava_path
#else
//debug:其它设备, 先假定义一下, 需修改
typedef struct
{
    s32 ff_reserved;        // pointer to ffInternal        
    s32 ff_fsize;           // file size
    u32 ff_attrib;          // attribute found
    u16 ff_ftime;           // file time
    u16 ff_fdate;           // file date
    s16 ff_drive;           // the target drive
    u8  ff_name[260 * 2];   // found file name
    s32 ff_StartLump;
} DSTAT;
#define FileGetFirst(ptr, path) -1
#define FileGetNext(ptr)        -1
#define FileDone(ptr)
#define sfname                  ff_name
#define lfname                  ff_name
#define fattribute              ff_attrib
#define ADIRENT                 0x10
#define fcrdate                 ff_fdate
#define fcrtime                 ff_ftime
#define _DIR_FILTER             "*.*"
#endif

static DSTAT dstat;
static DSTAT* p_dstat = NULL;

static DSTAT* GetFirst(void)
{
    _cpu_1x();
    if (p_dstat != NULL)
    {
        FileDone(p_dstat);
        p_dstat = NULL;
    }
    p_dstat = &dstat;
#if _USE_DEVICE_TYPE == 1   //BBK9288
    _find_dir = 2;
    p_dstat->fattribute |= ADIRENT;
    strcpy(p_dstat->sfname, "..");
#else
    if (FileGetFirst(p_dstat, _DIR_FILTER) != 0) //不成功返回非0
    {
    #if _USE_DEVICE_TYPE != 1
        FileDone(p_dstat);
        p_dstat = NULL;
    #endif
    }
#endif
    _cpu_2x();
    return p_dstat;
}

static DSTAT* GetNext(void)
{
    _cpu_1x();
#if _USE_DEVICE_TYPE == 1   //BBK9288
    if (_find_dir == 2)
    {
        _find_dir = 1;
        p_dstat = &dstat;
        if (FileGetFirst(p_dstat, _DIR_FILTER) != 0) //不成功返回非0
        {
            goto FIND_FIRST2;
        }
    }
    else
#endif
    if (p_dstat != NULL && FileGetNext(p_dstat) != 0) //不成功返回非0
    {
        FileDone(p_dstat);
        p_dstat = NULL;
    #if _USE_DEVICE_TYPE == 1   //BBK9288
    FIND_FIRST2:
        if (_find_dir)
        {
            _find_dir = 0;
            p_dstat = &dstat;
            if (FileGetFirst2(p_dstat, _DIR_FILTER) != 0) //不成功返回非0
            {
                FileDone(p_dstat);
                p_dstat = NULL;
            }
        }
    #endif
    }
    _cpu_2x();
    return p_dstat;
}

static void DirClose(void)
{
    _cpu_1x();
    if (p_dstat != NULL)
    {
        FileDone(p_dstat);
        p_dstat = NULL;
    }
    _cpu_2x();
}

static void _tips_text(char* text)
{
    int x, y;
    int len;
    len = strlen(text);
    x = (_lcd_w - (6 * len + 8)) >> 1;
    y = (_lcd_h - (12 + 8)) >> 1;
    Box(x, y, x + (6 * len + 8), y + (12 + 8), 1, 0);
    Box(x + 1, y + 1, x + (6 * len + 7), y + (12 + 7), 0, 2);
    TextOut(x + 4, y + 4, text, 0x41);
}

static char _tips_delay(u32 ms)
{
    int n;
    char key, last_key;
    last_key = CheckKey(128);
    ms >>= 2;   // /= 4
    for (n = 0; n < ms; n++)
    {
        key = CheckKey(128);
        if (key && key != last_key)
        {
            //getchar();
            break;
        }
        Delay(4);
    }
    return key;
}

#if _USE_SOUND != 0
static void _tips_volume(int ms)
{
    char buf[32];
    sprintf(buf, "[K] 音量%d/15 [L]", System.SndGetVolume());
    _tips_text(buf);
    _tips_delay(ms);
}
#endif

static char _getchar_key = 0;
static char _getchar_tick;
static int _getchar_delay = 500;
static char getchar_ex()
{
    char tick_sub;
    for (;;)
    {
        if (_getchar_key == 0 || CheckKey(128) == 0)
        {
            _getchar_key = getchar();
            _getchar_delay = 500;
            _getchar_tick = Getms();
            break;
        }
        Delay(4);
        if (CheckKey(_getchar_key) == 0)
        {
            continue;
        }
        tick_sub = Getms() - _getchar_tick;
        if (tick_sub * 4 >= _getchar_delay)
        {
            _getchar_tick = _getchar_tick + tick_sub;
            _getchar_delay = 120;
            break;
        }
    }
    return _getchar_key;
}

#if _USE_SUB_DIR != 0
s16 _flist_pos = 0, _flist_startpos = 0;
#endif
u8 _flist_mode = 0;
short FileList(u8* fname)
{
    static const u8 bmp_dir[24] =
    {
        0X00,0X00,0X7E,0X00,0X81,0XC0,0XFE,0X20,0X80,0X20,0X80,0X20,
        0X80,0X20,0X80,0X20,0X80,0X20,0X80,0X20,0X7F,0XE0,0X00,0X00,
    };
    static const u8 bmp_etc[24] =
    {
        0X00,0X00,0X7F,0X00,0X42,0X80,0X43,0XC0,0X40,0X40,0X40,0X40,
        0X40,0X40,0X40,0X40,0X40,0X40,0X40,0X40,0X40,0X40,0X7F,0XC0,
    };
    static const u8 bmp_dir32[32/8*32] =
    {
    	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE0, 0x0F, 0xFF, 0xFF, 0xEF, 0xE7, 0xFF, 0xFF, 
    	0xEF, 0xF7, 0xFF, 0xFF, 0xEF, 0xF8, 0x00, 0x03, 0xEF, 0xFF, 0xFF, 0xFB, 0xEF, 0xFF, 0xFF, 0xFB, 
    	0xEC, 0x00, 0x00, 0x1B, 0xE8, 0x00, 0x00, 0x0B, 0xEB, 0xFF, 0xFF, 0xEB, 0xE8, 0x00, 0x00, 0x0B, 
    	0xEB, 0xFF, 0xFF, 0xEB, 0x80, 0x00, 0x00, 0x00, 0xBF, 0xFF, 0xFF, 0xFE, 0xBF, 0xFF, 0xFF, 0xFE, 
    	0xBF, 0xFF, 0xFF, 0xFE, 0xDF, 0xFF, 0xFF, 0xFD, 0xDF, 0xFF, 0xFF, 0xFD, 0xDF, 0xFF, 0xFF, 0xFD, 
    	0xDF, 0xFE, 0x00, 0x3D, 0xDF, 0xFE, 0xFF, 0xBD, 0xEF, 0xFE, 0x89, 0xBB, 0xEF, 0xFE, 0xFF, 0xBB, 
    	0xEF, 0xFE, 0x80, 0xBB, 0xEF, 0xFE, 0xFF, 0xBB, 0xEF, 0xFE, 0x00, 0x3B, 0xF7, 0xFF, 0xFF, 0xF7, 
    	0xF7, 0xFF, 0xFF, 0xF7, 0xF7, 0xFF, 0xFF, 0xF7, 0xF0, 0x00, 0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF
    };
    static const u8 bmp_app32[32/8*32] =
    {
    	0xE0, 0x00, 0x03, 0xFF, 0xC0, 0x00, 0x01, 0xFF, 0xCF, 0xFF, 0xF9, 0xFF, 0xC8, 0x00, 0x09, 0xFF, 
    	0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 
    	0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 
    	0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 
    	0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 0xCB, 0xFF, 0xE9, 0xFF, 0xC8, 0x00, 0x09, 0xFF, 
    	0xCF, 0xFF, 0xF9, 0xFF, 0xCB, 0xFF, 0xF8, 0x11, 0xCB, 0xFF, 0xF8, 0xC6, 0xCB, 0xDF, 0xD8, 0x4D, 
    	0xCB, 0xAA, 0xA9, 0x79, 0xCB, 0x8A, 0x89, 0xBB, 0xCB, 0xAA, 0xA9, 0xBB, 0xC8, 0xAD, 0xA9, 0x69, 
    	0xCF, 0xFF, 0xF8, 0x4D, 0xC7, 0xFF, 0xF0, 0xD6, 0xE0, 0x00, 0x02, 0x31, 0xF0, 0x00, 0x07, 0xFF
    };
#if _USE_SUB_DIR == 0
    static int _flist_pos = 0, _flist_startpos = 0;
#endif
    static u8 disp_volume = 1;
    int MAX_LINES;
    DSTAT* SymNext;
    //u8 ext_name[6];
    int j, line, skip, is_cache_line, pos, startpos, select, draw_update;
    u32 xx, yy, ww;
    int y0;
//#if USE_GRAY_MODE != 0
    int gmode;
//#endif
    char* ext;
    char flist[LCD_REAL_HEIGHT / 12][32];
    //
    //
    int rec_w, rec_h;
    int _LINE_H;
    int _FONT_H;
    u8 spec_offset;
    //
    rec_w = _lcd_w;
    rec_h = _lcd_h;
    xx = 0;
    yy = 0;
    gmode = SetGraphMode(1);
    //SetDrawDest(DRAW_SCREEN);
    if (_EmuRunning == 2)
    {
    #if _USE_DEVICE_TYPE == 1
        shift_key = rec_shift_key;
    #endif
        pos = _flist_pos;
        startpos = _flist_startpos;
    }
    else
    {
        pos = 0;
        startpos = 0;
    }
    _flist_mode = (_flist_mode & 1) | 0x80;//严格依赖0和1, 防止别值出现BUG
    draw_update = 3;
    for (;;)
    {
        if (_flist_mode & 0x80)
        {
            _flist_mode &= 0x7f;
            if (_flist_mode)
            {
            #if LCD_REAL_WIDTH == 480
                SetScreenSize(240, LCD_REAL_HEIGHT / 2);
            #else
                SetScreenSize(LCD_REAL_WIDTH, LCD_REAL_HEIGHT);
            #endif
                _LINE_H = 40;
                _FONT_H = 16;
                MAX_LINES = _lcd_h / _LINE_H * 2;
                spec_offset = (((_lcd_w >> 1) - _LINE_H - 8) / _FONT_H) << 1;
            }
            else
            {
                SetScreenSize(rec_w, rec_h);
                _LINE_H = 12;
                _FONT_H = 12;
                MAX_LINES = _lcd_h / _LINE_H;
                spec_offset = 30;
            }
            y0 = (_lcd_h - _lcd_h / _LINE_H * _LINE_H) >> 1;
        }
        //
        if (startpos < 0)
        {
            startpos = 0;
        }
        if (draw_update != 0)
        {
            Clear_LCD_MEM();
            skip = 0;
            if (draw_update == 3)
            {// 重置列表, 从0开始刷新
                line = 0;
                //
                skip = startpos;
                if (skip < 0)
                {
                    skip = 0;
                }
                is_cache_line = 1;
                SymNext = GetFirst();
            #if _USE_DEVICE_TYPE == 0   //MJ6x88
                if (SymNext->sfname[0] == '.')
                {
                    SymNext = GetNext();    //名人二级目录多一个. 取消之
                }
            #endif
                if (SymNext != NULL && startpos == 0 && pos <= 1)
                {
                    if (SymNext->sfname[0] == '.')
                    {// 名人根目录没有.和..  二级目录有.和..
                        pos = 1 + _flist_mode; //2, 已经取消了.
                    }
                }
            }
            else if (draw_update == 2)
            {// 从一页顶部开始刷新
                line = 0;
            }
            /*if (startpos == 0)
            {// 名人不需要补..
                strcpy(flist[0], "..");
                flist[0][31] = 0;
                if (line == 0) line++;
                if (SymNext != NULL && pos <= 1)
                {
                    pos = 1;
                }
            }*/
            while (line < MAX_LINES && (is_cache_line || (SymNext = GetNext()) != NULL))
            {  
                is_cache_line = 0;
                if (skip > 0)
                {
                    skip--;
                }
                else
                {
                    memcpy(flist[line], SymNext->lfname, 30);
                    flist[line][29] = 0;
                    flist[line][30] = flist[line][spec_offset];
                    flist[line][spec_offset] = 0; //截断
                    flist[line][31] = (SymNext->fattribute & ADIRENT) ? 0 : 1; //0:dir, 1:file
                    line++;
                }
            }
            for (j = 0; j < line; j++)
            {
                if (_flist_mode)
                {
                    const u8* bmp_icon;
                    char* fn;
                    u8 offset;
                    u8 bmp_type;
                    u8 bmp_tmp[192];
                    //
                    bmp_icon = bmp_app32;
                    bmp_type = DRAW_NOT;
                    offset = 0;
                    ext = 0;
                    fn = flist[j];
                    fn[spec_offset] = fn[30];
                    if (fn[31] == 0)
                    {
                        bmp_icon = bmp_dir32;
                    }
                    else if ((ext = strrchr(fn, '.')) && (!strcmp(ext, ".pac") || !strcmp(ext, ".PAC")))
                    {
                        u32 fbase, flen;
                        FILE_P fp;
                        fp = pac_open(fn, ".bmp", &fbase, &flen, 1);
                        if (fp != FOPEN_ERROR)
                        {
                            fread(bmp_tmp, 1, sizeof(bmp_tmp), fp);
                            offset = bmp_tmp[0x0A];
                            bmp_icon = bmp_tmp + offset;
                            if (bmp_tmp[offset - 4] == 0)
                            {
                                bmp_type = 0;
                            }
                            fclose(fp);
                        }
                    }
                    fn[spec_offset] = 0;
                    xx = (j & 1) ? (_lcd_w >> 1) : 8;
                    yy = y0 +_LINE_H * (j >> 1);
                    WriteBlock(xx, yy + (_LINE_H - 32 >> 1), 32, 32, DRAW_SCREEN|bmp_type, bmp_icon);
                    if (ext) *ext = 0;
                    TextOut(xx + _LINE_H, yy + (_LINE_H - _FONT_H >> 1), fn, DRAW_SCREEN | DRAW_FONT_L);
                    if (ext) *ext = '.';
                    _getchar_tick = Getms();
                }
                else
                {
                    WriteBlock(8, y0 + _LINE_H * j, 16, 12, DRAW_SCREEN, flist[j][31] == 0 ? bmp_dir : bmp_etc);
                    TextOut(8 + _LINE_H, y0 + _LINE_H * j + (_LINE_H - _FONT_H >> 1), flist[j], DRAW_SCREEN);
                }
            }
            if (/*startpos == 0 && */_lava_usr_str[0] != 0)
            {
                _lava_usr_str[sizeof(_lava_usr_str) - 1] = 0;
                TextOut(_lcd_w - 6 * strlen(_lava_usr_str), 0, _lava_usr_str, DRAW_SCREEN);
            }
            draw_update = 0;
        }
        else //if (draw_update == 0)
        {
            Box(xx, yy + (_LINE_H - _FONT_H >> 1), xx + ww, yy + (_FONT_H - 1) + (_LINE_H - _FONT_H >> 1), 1, 2);
        }
        if (SymNext == NULL && pos >= startpos + line)
        {
            pos = startpos + line - 1;
        }
        //
        select = pos - startpos;
        ww = strlen(flist[select]);
        if (_flist_mode && flist[select][0] != '.')
        {
            ext = strrchr(flist[select], '.');
            if (ext)
            {
                ww -= strlen(ext);
            }
        }
        ww *= _FONT_H >> 1;
        //
        /*if (_flist_mode)
        {
            xx = ((select & 1) ? (_lcd_w >> 1) : 8) + _LINE_H;
            yy = y0 +_LINE_H * (select >> 1);
        }
        else
        {
            xx = 8 + _LINE_H;
            yy = y0 + _LINE_H * select;
        }*/
        // 上面代码的优化写法成下面的
        xx = ((select & _flist_mode) ? (_lcd_w >> 1) : 8) + _LINE_H;
        yy = y0 +_LINE_H * (select >> _flist_mode);
        //
        Box(xx, yy + (_LINE_H - _FONT_H >> 1), xx + ww, yy + (_FONT_H - 1) + (_LINE_H - _FONT_H >> 1), 1, 2);
    #if _USE_SOUND != 0
        if (_lava_snd)
        {
            Line(0, 0, 20, 20, 1);
        }
        if (_lava_snd_fid)
        {
            Line(20, 0, 40, 20, 1);
        }
        if (disp_volume)
        {
            #if _USE_DEVICE_TYPE == 1 //BBK9288
            disp_volume = AudioDriverGetVolume();
            if (disp_volume == 80 || disp_volume == 65)
            {
                System.SndSetVolume(3);
            }
            #endif
            disp_volume = 0;
            _tips_volume(500);
            draw_update = 3;
            continue;
        }
    #endif
        //
        j = MAX_LINES;
        switch (getchar_ex()/*lava_getchar()*/)
        {
            case 'w':
            case KEY_UP:
                j = 1 + _flist_mode;
                if (pos >= j)
                {
                    pos -= j;
                }
                if (pos - startpos < 0)
                {
                    draw_update = 3;
                    startpos -= j;
                }
                break;
            case 'a':
            case KEY_LEFT:
                j = _flist_mode ? 1 : MAX_LINES;
                if (_flist_mode && select > 0)
                {
                    pos--;
                    break;
                }
            case KEY_PU:
                if (startpos == 0)
                {
                    pos = 0;
                    break;
                }
                draw_update = 3;
                if (pos >= MAX_LINES)
                {
                    pos -= j;
                    startpos -= MAX_LINES;
                }
                else if (pos > 0)
                {
                    pos = 0;
                    startpos = 0;
                }
                break;
            case 's':
            case KEY_DOWN:
                j = 1 + _flist_mode;
                if (select < line - j)
                {
                    pos += j;
                }
                else if ((SymNext = GetNext()) != NULL)
                {
                    is_cache_line = 1;
                    pos += j;
                }
                if (pos - startpos >= MAX_LINES)
                {// 下拉滚动一行
                    memcpy(flist[0], flist[j], sizeof(flist[0]) * (MAX_LINES - j));
                    line -= j;
                    startpos += j;
                    draw_update = 1;
                }
                break;
            case 'd':
            case KEY_RIGHT:
                j = _flist_mode ? 1 : MAX_LINES;
                if (_flist_mode && select < MAX_LINES - 1)
                {
                    pos++;
                    break;
                }
            case KEY_PD:
                if ((SymNext = GetNext()) != NULL)
                {
                    is_cache_line = 1;
                    pos += j;
                    startpos += MAX_LINES;
                    draw_update = 2;
                }
                else
                {
                    pos = startpos + line - 1;
                }
                break;
            case KEY_F1:
                if (_EmuRunning == 2)
                {
                    if (++_flist_mode >= 2)
                    {
                        _flist_mode = 0;
                    }
                    _flist_mode |= 0x80;
                    draw_update = 3;
                }
                break;
            case KEY_F4:
                _cpu_2x_enabled = !_cpu_2x_enabled;
                _tips_text(_cpu_2x_enabled ?
                    #if _USE_DEVICE_TYPE == 0
                        "CPU性能模式" : "CPU正常模式"
                    #elif _USE_DEVICE_TYPE == 1
                        "拉伸时加粗"  : "拉伸时渐变"
                    #else
                        "液晶无间隙"  : "液晶无间隙"
                    #endif
                    );
                _cpu_2x();
                while (CheckKey(128)) Delay(4);
                _Delay_Test();
                _tips_delay(300);
                draw_update = 3;
                break;
            case KEY_ENTER:
            //#if USE_GRAY_MODE != 0
                SetGraphMode(gmode);
            //#endif
                DirClose();
                flist[select][spec_offset] = flist[select][30];
                strcpy(fname, flist[select]);
                if (_EmuRunning == 2)
                {
                    _flist_pos = pos;
                    _flist_startpos = startpos;
                #if _USE_DEVICE_TYPE == 1
                    shift_lock = 0;
                    if (strstr(fname, "2004") || strstr(fname, "神州") || strstr(fname, "Jackal") || strstr(fname, "失落的幻想"))
                    {
                        shift_key = 'z';
                        shift_lock = 1;
                    }
                    else if (strstr(fname, "凤凰") || strstr(fname, "雪人传奇"))
                    {
                        shift_key = 'a';
                        shift_lock = 1;
                    }
                    else if (strstr(fname, "白白快跑"))
                    {
                        shift_key = 'z';
                        shift_lock = 1;
                    }
                    else if (strstr(fname, "冒险岛"))
                    {
                        shift_key = 'u';
                    }
                #endif
                }
                SetScreenSize(rec_w, rec_h);
                return -1;
            case KEY_ESC:
                *fname = '\0';
                goto RETURN_0;
            #if _USE_SOUND != 0
            case 'l':
            {
                System.SndSetVolume(System.SndGetVolume() + 1);
                _tips_volume(200);
                draw_update = 3;
                break;
            }
            case 'k':
            {
                System.SndSetVolume(System.SndGetVolume() - 1);
                _tips_volume(200);
                draw_update = 3;
                break;
            }
            #endif
        }
    }
RETURN_0:
//#if USE_GRAY_MODE != 0
    SetGraphMode(gmode);
//#endif
    DirClose();
    SetScreenSize(rec_w, rec_h);
    return 0;
}

///////////////////////////////////////////////////
// LAVA 2.0
///////////////////////////////////////////////////
short GetFileNum(addr path)
{// debug:path参数无效
    int n = 0;
    DSTAT* SymNext;
    SymNext = GetFirst();
    if (SymNext->sfname[0] == '.')
    {     
        SymNext = GetNext();    //名人二级目录多一个. 取消之
    }
    while (SymNext != NULL)
    {
        n++;
        SymNext = GetNext();
    }
    DirClose();
    return n;
}

short FindFile(short from, short num, addr buf)
{
    int n;
    DSTAT* SymNext;
    SymNext = GetFirst();
    if (SymNext->sfname[0] == '.')
    {     
        SymNext = GetNext();    //名人二级目录多一个. 取消之
    }
    for (n = 0; n < from; n++)
    {
        SymNext = GetNext();
    }
    for (n = 0; n < num; n++)
    {
        if (SymNext == NULL)
        {
            break;
        }
        memcpy(buf, SymNext->lfname, 15);
        buf += 15;
        *buf++ = 0;
        SymNext = GetNext();
    }
    DirClose();
    return n;   
}

static short _load_lvm_bg(void)
{
    FILE_P fp;
    int res;
    char fn[32];
    if ((_lcd_w == LCD_REAL_WIDTH && _lcd_h == LCD_REAL_HEIGHT)
     || (_lcd_w * 2 == LCD_REAL_WIDTH && _lcd_h * 2 == LCD_REAL_HEIGHT)
     || (_lcd_w * 3 == LCD_REAL_WIDTH && _lcd_h * 3 == LCD_REAL_HEIGHT)
    )
    {
        return 0;
    }
    res = 0;
    _cpu_1x();
#if LCD_REAL_WIDTH == 320 && LCD_REAL_HEIGHT == 240
    sprintf(fn, "/LavaData/LVM_BG%d.bmp", _lava_graph_mode);
    fp = fopen_rb(fn);
    if ((long)fp > FOPEN_ERROR)
    {
        fseek(fp, 2 + 13 * 4 + 4 * (1 << _lava_graph_mode), SEEK_SET);
        fread(_HW_GBUF, 1, (LCD_REAL_WIDTH * _lava_graph_mode >> 3) * LCD_REAL_HEIGHT, fp);
        fclose(fp);
        res = 1;
    }
    else
#endif
    {
        /*memset(_HW_GBUF, 0x55, (LCD_REAL_WIDTH * _lava_graph_mode >> 3) * LCD_REAL_HEIGHT);
        res = 1;*/
    }
    _cpu_2x();
    return res;
}

void SetScreenSize(short w, short h)
{
    u8 need_load_bg = 0;
    if (_lcd_w != w || _lcd_h != h)
    {
        u8 gmode = _lava_graph_mode == 0 ? 1 : _lava_graph_mode;
        _lcd_w = w; _lcd_wb = _lcd_w * gmode >> 3;
        _lcd_h = h;
        if (LCD_REAL_HEIGHT - (int)(_lcd_h * (LCD_REAL_WIDTH / _lcd_w)) >= 16)
        {
            need_load_bg = 1;
        }
    }
    if (_lcd_w != 160 || _lcd_h != 80 || _lava_graph_mode > 1)
    {
        LCD_MEM = _LCD_MEM;
        LCD_BUF = _LCD_BUF;
    }
    if (need_load_bg)
    {
        need_load_bg = 0;
        if (_load_lvm_bg() == 0)
        {
            Clear_LCD_Real();
        }
    }
}

//原型　int SetGraphMode(int mode);
//说明　mode=1，2色模式
//      mode=4，16色模式
//      mode=8，256色模式
//      mode=0，不改变图形模式，仅获取当前图形模式
//      成功时返回原来的图形模式
//      试图设置硬件不支持的图形模式，会返回0
s16 SetGraphMode(s16 mode)
{
    static int rec_w, rec_h;
    u16 old_mode = _lava_graph_mode;
    mode = (u8)mode;
    if (mode != 1 || _lcd_w != 160 || _lcd_h != 80)
    {
        LCD_MEM = _LCD_MEM;
        LCD_BUF = _LCD_BUF;
    }
    if (mode == 1 || mode == 2 || mode == 4 /*|| mode == 8*/)
    {
        if (_lava_graph_mode != (u16)mode || rec_w != _lcd_w || rec_h != _lcd_h || _force_graph_mode)
        {
            rec_w = _lcd_w;
            rec_h = _lcd_h;
            //Clear_LCD_Real();
            if (mode == 1)
            {
                if (_cpu_type == _CPU_6X88)
                {
                #if LCD_REAL_WIDTH == 240 && LCD_REAL_HEIGHT == 160
                    if (_lcd_w == 160 && _lcd_h == 80)
                    {
                        SCREEN_6X88_REG = SCREEN_6X88_2BPP; //硬件切换//用4灰度代替单色
                    }
                    else
                #endif
                    {
                        SCREEN_6X88_REG = SCREEN_6X88_1BPP; //硬件切换
                    }
                }
                else
                {
                    
                }
            }
            else if (mode == 2)
            {
                if (_cpu_type == _CPU_6X88)
                {
                    SCREEN_6X88_REG = SCREEN_6X88_2BPP; //硬件切换
                }
                else
                {
                    mode = 1;
                    old_mode = 0;
                }
            }
            else if (mode == 4)
            {
                if (_cpu_type == _CPU_6X88)
                {
                    SCREEN_6X88_REG = SCREEN_6X88_4BPP; //硬件切换
                }
                else
                {
                    mode = 1;
                    old_mode = 0;
                }
            }
            //
            if (_force_graph_mode)
            {
                _force_graph_mode = 0;
                return old_mode;
            }
            //
            switch (mode)
            {
                case 1: and_mask = 7; r_shift = 3; break;
                case 2: and_mask = 3; r_shift = 2; break;
                case 4: and_mask = 1; r_shift = 1; break;
                default: and_mask = 0; r_shift = 0; break;  //256色, 备用
            }
            _lava_graph_mode = (u16)mode;
            _lcd_wb = _lcd_w >> r_shift;
            _bgcolor = 0;
            _fgcolor = (1 << _lava_graph_mode) - 1;
            if (_load_lvm_bg() == 0)
            {
                Clear_LCD_Real();
            }
            //SetPalette();
            Clear_LCD_MEM();
            Clear_LCD_BUF();
        }
    }
    else if (mode != 0)
    {
        old_mode = 0;
    }
    return old_mode;
}

void SetBgColor(s16 color)
{
    if (_lava_graph_mode == 1) //黑白模式不允许交换bg fg颜色
    {
        return;
    }
    _bgcolor = color & ((1 << _lava_graph_mode) - 1);
}

void SetFgColor(s16 color)
{
    if (_lava_graph_mode == 1) //黑白模式不允许交换bg fg颜色
    {
        return;
    }
    _fgcolor = color & ((1 << _lava_graph_mode) - 1);
}

void Fade(s16 bright)
{
    int h, x;
    u8 *src, *dst;
    u8 fa;
    if (_lava_graph_mode == 1)
    {
        return;
    }
    src = LCD_BUF + LCD_BUF_ADD;
    dst = LCD_MEM + LCD_BUF_ADD;
    if (_lava_graph_mode == 2)
    {
        fa = (bright & 0x03) ^ 0x03;
        fa |= fa << 2;
        fa |= fa << 4;
    }
    else if (_lava_graph_mode == 4)
    {
        fa = (bright & 0x0f) ^ 0x0f;
        fa |= fa << 4;
    }
    else //if (_lava_graph_mode == 8)
    {
        fa = (bright & 0xff) ^ 0xff;
    }    
    h = _lcd_h;
    while (h-- > 0)
    {
        u8 mask = byte_mask[_lava_graph_mode]; //1:0x80, 2:0xc0, 4:0xf0, 8:0xff
        for (x = 0; x < _lcd_w; x++)
        {
            if ((*src & mask) < (fa & mask))
            {
                *dst = *dst & ~mask | (fa & mask);
            }
            mask >>= _lava_graph_mode;
            if (mask == 0)
            {
                mask = byte_mask[_lava_graph_mode];
                dst++;
                src++;
            }
        }
        dst += LCD_VRAM_WB - _lcd_wb;
        src += LCD_VRAM_WB - _lcd_wb;
    }
    need_update_lcd = 1;
    clip_type = 1;
    update_clip(0, 0, _lcd_w - 1, _lcd_h - 1);
    _RefreshLcd();
}

// LAVAX 2.0
void lava_FlmDecode(addr src, addr dst)
{
    u8 count;
    u8 tmp;
    u8 delta;
    u8* end_src;
    u16 length;
    length = ((*(src+1)<<8 | *src) & 0x1fff) - 2;
    tmp = *(src+1) >> 5;
    //
    src = src + 2;
    end_src = src + length;
    if (tmp == 0)
    {
        memcpy(dst, src, length);
    }
    else if (tmp == 1)
    {// 目标=源数值或变化
        while (src < end_src)
        {
            tmp = *src++;
            count = tmp & 0x3f;
            if (count == 0)
            {
                count = 0x40;
            }
            //
            if (tmp < 0x40)
            {// *dst = 0x00
                /*do
                {
                    *dst++ = 0;
                } while(--count);*/
                memset(dst, 0, count);
                dst += count;
            }
            else if (tmp < 0x80)
            {// *dst = 0xff
                /*do
                {
                    *dst++ = 0xff;
                } while(--count);*/
                memset(dst, 0xff, count);
                dst += count;
            }
            else if (tmp < 0xc0)
            {// *dst = *src
                /*do
                {
                    *dst++ = *src++;
                } while(--count);*/
                memcpy(dst, src, count);
                dst += count;
                src += count;
            }
            else
            {// *dst = delta
                delta = *src++;
                /*do
                {
                    *dst++ = delta;
                } while(--count);*/
                memset(dst, delta, count);
                dst += count;
            }
        }
    }
    else if (tmp == 2)
    {// 目标+=源数值或变化
        while (src < end_src)
        {
            tmp = *src++;
            count = tmp & 0x3f;
            if (count == 0)
            {
                count = 0x40;
            }
            //
            if (tmp < 0x40)
            {//*dst += 0x00;
                dst += count;  
            }
            else if (tmp < 0x80)
            {//*dst += 0xff;
                do
                {
                    --(*dst++);
                } while(--count);
            }
            else if (tmp < 0xc0)
            {//*dst += *src;
                do
                {
                    *dst++ += *src++;;
                } while(--count);
            }
            else
            {//*dst += delta;
                delta = *src++;
                do
                {
                    *dst++ += delta;
                } while(--count);
            }
        }
    }
}

#define LTRUE   0xffffffff
#define LFALSE  0
//LAVA扩展函数
void lava_SndSetVolume(int vol)
{
    if (vol < 0) vol = 0;
    if (vol > 15) vol = 15;
#if _USE_DEVICE_TYPE == 0   //MJ6x88
    SysSetVolume(vol + 1);       //MJ API:1 ~ 16, LAVA API:0 ~ 15
#elif _USE_DEVICE_TYPE == 1 //BBK9288
    vol = vol * 99 / 15;
    AudioDriverSetVolume(vol);
#else
#endif
}

long lava_SndGetVolume(void)
{
#if _USE_DEVICE_TYPE == 0   //MJ6x88
    return (SysGetVolume() - 1) & 15;   //MJ API:1 ~ 16, LAVA API:0 ~ 15
#elif _USE_DEVICE_TYPE == 1 //BBK9288
    return (AudioDriverGetVolume() * 15 + 50) / 99;
#else
    return 0;
#endif
}

#if _USE_DEVICE_TYPE == 1
BOOL VoicePlay(VoiceHandle snd)
{
    AUDIOPLAYPARAM ap;
    ap.Start = _lava_sndplay_base_time;
    ap.End = 0;
    ap.Loop = 1;
    return AudioPlay(snd, &ap);
}
BOOL VoiceIsRun(void)
{
    AUDIOSTATUS v;
    if (AudioGetStatus(_lava_snd, &v))
    {
        return v.IsRunning;
    }
    return FALSE;
}
#endif

long lava_SndPlayFile(char fid, long len, long arg)
{
#if _USE_SOUND != 0
    return fid == _lava_snd_fid /*&& len > 0*/ && arg == 0x18007 && _lava_snd && VoicePlay(_lava_snd) ? LTRUE : LFALSE;
#else
    return LFALSE;
#endif
}

long lava_SndStop(void)
{
#if _USE_SOUND != 0
    _lava_snd_pause = 0;
    return _lava_snd && VoiceStop(_lava_snd) ? LTRUE : LFALSE;
#else
    return LTRUE;
#endif
}

long lava_SndPause(void)
{
#if _USE_SOUND != 0
    _lava_snd_pause = 1;
    return _lava_snd && VoicePause(_lava_snd) ? LTRUE : LFALSE;
#else
    return LFALSE;
#endif
}

long lava_SndResume(void)
{
#if _USE_SOUND != 0
    _lava_snd_pause = 0;
    return _lava_snd && VoiceResume(_lava_snd) ? LTRUE : LFALSE;
#else
    return LFALSE;
#endif
}

long lava_SndOpen(void)
{
#if _USE_SOUND != 0
    if (_lava_snd_fid != 0 && _lava_snd == 0)
    {
        u8 keep_mask = _cpu_keep_mask | BIT(0);
    #if _USE_DEVICE_TYPE == 0   //MJ6x88
        MVoicePlayParam v;
        memset(&v, 0, sizeof(v));
        v.playMode = VOICE_MODE_FILENAME;   //文件名模式播放
        v.playType = VOICE_TYPE_MP3;        //VOICE_TYPE_MP3, VOICE_TYPE_WAV, VOICE_TYPE_DEFAULT(扩展名)
        v.pDataSource = _lava_snd_fname;    //一个mp3文件   
        v.dwPlayCycles = 1;                 //0表示一直循环播放
        //v.dwPlayStart = 0;                //从头开始播放
        //v.dwPlayLength = 0;               //0表示全文播放
        //v.pCallBackFunc = NULL;           //没有回调函数
    #elif _USE_DEVICE_TYPE == 1 //BBK9288
        AUDIOOPENPARAM v;
        memset(&v, 0, sizeof(v));
        v.Type = AOT_MP3;
        v.Mode = AOM_NOLYRIC;
        v.Filename = _lava_snd_fname;
    #endif
        _lava_sndplay_base = 0;
        _lava_sndplay_base_time = 0;
        //
        _cpu_keep_mask = 0;
        if (_IS_6388())
        {
            _cpu_restore();
        }
        else
        {
            _cpu_1x();
        }
        _cpu_keep_mask = keep_mask;
        //
        _lava_snd_pause = 0;
        _lava_snd = VoiceOpen(&v);
        return _lava_snd ? LTRUE : LFALSE;
    }
#endif
    return LFALSE;
}

long lava_SndClose(void)
{
#if _USE_SOUND != 0
    long res = _lava_snd && VoiceClose(_lava_snd) ? LTRUE : LFALSE;
    _lava_snd = 0;
    _lava_snd_pause = 0;
    //
    _cpu_keep_mask &= ~BIT(0);
    if (_IS_6388())
    {
        _cpu_init();
    }
    _cpu_2x();
    return res;
#else
    return LTRUE;
#endif
}

long lava_SndIfEnd(void)
{
#if _USE_SOUND != 0
    return _lava_snd && VoiceIsRun() || _lava_snd_pause ? LFALSE : LTRUE;
#else
    return LTRUE;
#endif
}

long lava_SndGetPlay(void)
{// + v.dwHeadLength
#if _USE_SOUND != 0
  #if _USE_DEVICE_TYPE == 0     //BBK9288
    MVoicePlayParam v;
    if (_lava_snd && VoiceGetParam(_lava_snd, &v))
    {
        return ((u32)(v.dwPlayOffset - _lava_sndplay_base) >> 1);    //TC800的ram是16位, 定位和常规理解比需>>1
    }
  #elif _USE_DEVICE_TYPE == 1   //BBK9288
    AUDIOSTATUS v;
    if (_lava_snd && _lava_snd_fid && AudioGetStatus(_lava_snd, &v))
    {
        float per = (float)v.CurrentTime / v.TotalTime;
        u32 offset = (u32)(_flen[_lava_snd_fid - 1] * per);
        if (offset >= _lava_sndplay_base)
        {
            offset -= _lava_sndplay_base;
        }
        else
        {
            offset = 0;
        }
        return (offset >> 1);
    }
  #endif
    return -1;
#else
    return -1;
#endif
}

long lava_SndSetPlay(long offset_div2)
{// - v.dwHeadLength
#if _USE_SOUND != 0
  #if _USE_DEVICE_TYPE == 0     //BBK9288
    MVoicePlayParam v;
    if (_lava_snd && VoiceGetParam(_lava_snd, &v) && offset_div2 >= 0)
    {
        //v.dwPlayStart = (offset_div2 << 1);
        _lava_sndplay_base = (offset_div2 << 1);
        v.dwPlayOffset = _lava_sndplay_base;//v.dwPlayStart;
        VoiceSetParam(_lava_snd, &v);
        return offset_div2;                     //TC800的ram是16位, 定位和常规理解比需>>1
    }
  #elif _USE_DEVICE_TYPE == 1   //BBK9288
    AUDIOSTATUS v;
    if (_lava_snd && _lava_snd_fid && AudioGetStatus(_lava_snd, &v) && offset_div2 >= 0)
    {
        _lava_sndplay_base = (offset_div2 << 1);
        _lava_sndplay_base_time = (u32)((float)_lava_sndplay_base / _flen[_lava_snd_fid - 1] * v.TotalTime);
        AudioSeek(_lava_snd, _lava_sndplay_base_time, SEEK_SET);
        return offset_div2;
    }
  #endif
    return -1;
#else
    return -1;
#endif
}

long lava_SndPlay(long channel, addr arg);

/////////////////////////////////
void lava_fclose_all(void)
{
    int fid;
    for (fid = 1; fid <= FILES_MAX; fid++)
    {
        if (fid != (long)_font12_fp && fid != (long)_font16_fp)
        {
            lava_fclose(fid);
        }
    }
}

static void _Font_Open(void)
{
#if _USE_FONT12_FILE != 0
    if (_font12_fp == 0)
    {
        _font12_fp = (FILE*)(long)lava_fopen("/LavaData/font12.bin", "rb");
    }
#endif
#if _USE_FONT16_FILE != 0
    if (_font16_fp == 0)
    {
        _font16_fp = (FILE*)(long)lava_fopen("/LavaData/font16.bin", "rb");
    }
#endif
}

static void _Font_Close(void)
{
#if _USE_FONT12_FILE != 0
    if (_font12_fp)
    {
        lava_fclose((long)_font12_fp);
        _font12_fp = NULL;
    }
#endif
#if _USE_FONT16_FILE != 0
    if (_font16_fp)
    {
        lava_fclose((long)_font16_fp);
        _font16_fp = NULL;
    }
#endif
}

void* lava_malloc(u32 size)
{
    void* p = NULL;
#if _USE_DEVICE_TYPE == 0
    p = MemAlloc(size);
#else
    p = malloc(size);
#endif
    return p;
}

int lava_free(void* ptr)
{
    int res = 0;
#if _USE_DEVICE_TYPE == 0
    res = MemFree(ptr);
#else
    free(ptr);
#endif
    return res;
}

void lava_malloc_free()
{
    System.SndStop();
    System.SndClose();
    System.SndPlay(2, NULL);
    System.SndPlay(1, NULL);
    System.SndPlay(0, NULL);
    lava_fclose_all();
    //
    if (_pLAVA != NULL)
    {
        lava_free((void*)_pLAVA);
        _pLAVA = NULL;
    }
}

#ifdef WIN32
static u8* get_gbuf(void* mdc)
{
    BITMAPINFO* bInfo;
    bInfo = GraphGetBitMapInfo(NULL);
    return (u8*)&bInfo->bmiColors[2];
}
#endif

void lava_init(void)
{
    GetTime(&_time);
    lava_srand(_time.hour * 3600ul + _time.minute * 60 + _time.second);
    //
    _EmuRunning = 0xff;
#ifdef WIN32
    _cpu_type = _CPU_PC;
    _HW_GBUF = get_gbuf(NULL);
#else
  #if _USE_DEVICE_TYPE == 0     //MJ6xxx
    if (*(u32*)0x0300000 == 0x00051502)
    {// CPU ID == C33L05 (6x88)
        _cpu_type = _CPU_6X88;
        _HW_GBUF = (u8*)SCREEN_6X88_ADDR;
        SetLookupTable();
    }
    else
    {
        _cpu_type = _CPU_6000;
        _HW_GBUF = (u8*)SCREEN_6000_ADDR;
    }
  #elif _USE_DEVICE_TYPE == 1   //BBK9288
    _cpu_type = _CPU_6X88;
    _HW_GBUF = (u8*)SCREEN_6X88_ADDR;
    SetLookupTable();
  #elif _USE_DEVICE_TYPE == 2   //NP9588
    _cpu_type = _CPU_6X88;//_CPU_6X88;  //_CPU_6000
    _HW_GBUF = (u8*)SCREEN_6000_ADDR;
    SetLookupTable();
  #endif
#endif
    _cpu_backup();
    _cpu_2x();
    _lava_graph_mode = 0;
    _force_graph_mode = 0;
    and_mask = 7;
    r_shift = 3;
    _bgcolor = 0; _fgcolor = 1;
    _lcd_w = LCD_W;
    _lcd_h = LCD_H;
    _lcd_wb = _lcd_w >> r_shift;
    SetGraphMode(1);
    //
#if _USE_DEVICE_TYPE == 0
    GraphClearScreen(); //clrscr();
    GraphDisableRefresh();
#endif
    //ClockOn();
    //_Lcd_W0 = ScrRect->xy.x1;
    //_Lcd_H0 = ScrRect->xy.y1;
    //ScrRect->xy.x1 = _lcd_w - 1;
    //ScrRect->xy.y1 = _lcd_h - 1;
    //
    SetDrawDest(DRAW_SCREEN);
    SetScreen(0);
    ClearScreen();
    Refresh();
    //
    memset(_fp, 0, sizeof(_fp));
    memset(_flen, 0, sizeof(_flen));
    //
    _DrawType = 1;
    //
    _Delay_Init();
    _Font_Open();
    ChDir("/");
    //
    check_release_key();
    _clear_key_buf();
    //
    System.PY2GB = lava_PY2GB;
    System.FlmDecode = lava_FlmDecode;
    System.GetTickCount = lava_GetTickCount;
    //
    System.SndSetVolume = lava_SndSetVolume;
    System.SndGetVolume = lava_SndGetVolume;
    //
    System.SndPlayFile = lava_SndPlayFile;
    System.SndStop = lava_SndStop;
    System.SndPause = lava_SndPause;
    System.SndResume = lava_SndResume;
    System.SndOpen = lava_SndOpen;
    System.SndClose = lava_SndClose;
    System.SndIfEnd = lava_SndIfEnd;
    System.SndGetPlay = lava_SndGetPlay;
    System.SndSetPlay = lava_SndSetPlay; //LAVA中不存在
    System.SndPlay = lava_SndPlay;
}

#include <setjmp.h>
static jmp_buf _jmp_buf;
void lava_exit(short n)
{
    ChDir("/");
    //
    _Delay_DeInit();
    //
    lava_malloc_free();
//#if USE_GRAY_MODE != 0
#if _USE_DEVICE_TYPE == 2
    SetGraphMode(4);
#elif _USE_DEVICE_TYPE == 1
    SetGraphMode(2);
#else
    SetGraphMode(1);
#endif
//#endif
    _Font_Close();
    _cpu_1x();
    _cpu_restore();
    //
#if _USE_DEVICE_TYPE == 0
    GraphEnableRefresh();
#elif _USE_DEVICE_TYPE == 1
    fnGUI_bbk_ShowStatusBarAndDesktop(1, 1);
#endif
    //FolderCur(SYMSTR(recFolder), 1);
    //exit(n);
    //ApExit((MView *)FhWnd);
    //GuiDesktopHandleEvent(FhWnd, SYS_POWER_OFF);
    //SysWatchHotReset(SYS_INIT_ONOFF);
    //WindowHandleEvent(FhWnd, SYS_POWER_OFF);
    if (n == 0x5288)
    {
        return;
    }
#ifdef WIN32
    exit(n);
#else
    longjmp(_jmp_buf, 1);
    //SysWatchHotReset(SYS_INIT_ONOFF);
#endif
    while (1);
}

#if _USE_SOUND != 0
static MIXERSOURCE _lava_wav[3];
static u32 _lava_wav_check[3];
extern void debug(const char* fmt, ...);

#if _USE_DEVICE_TYPE == 0       //MJ6x88
#define MIXER_SOURCE_BUF        source->buffer
#define MIXER_SOURCE_LEN        source->size

#elif _USE_DEVICE_TYPE == 1     //BBK9288
#define MemAlloc(len)           malloc(len)
#define MemFree(p)              free(p)
#define MIXERFLAG_MEMORY        0
#define MIXERFLAG_TYPEMASK      3
#define MIXERFLAG_LOOP          0x100
#define MIXER_SOURCE_BUF        source->lpData
#define MIXER_SOURCE_LEN        source->dwLength
typedef struct {
    WORD        wFormatTag;         /* format type */
    WORD        nChannels;          /* number of channels (i.e. mono, stereo...) */
    DWORD       nSamplesPerSec;     /* sample rate */
    DWORD       nAvgBytesPerSec;    /* for buffer estimation */
    WORD        nBlockAlign;        /* block size of data */
    WORD        wBitsPerSample;     /* number of bits per sample of mono data */
    WORD        cbSize;             /* the count in bytes of the size of */
                    /* extra information (after cbSize) */
} WAVEFORMATEX;
#define  WAVE_FORMAT_PCM        0x0001  /*  Microsoft Corporation  */
static MIXEROPENPARAM _mixer_op;
static BOOL MixerOpenDriver(WAVEFORMATEX *pFormat, DWORD dwBufSize)
{
    _mixer_op.dwSampleRate  = pFormat->nSamplesPerSec;
    _mixer_op.nChannels     = pFormat->nChannels;
    _mixer_op.dwBufferSize  = dwBufSize;
    _mixer_op.dwReserved    = 0;
    return MixerOpen(&_mixer_op);
}
static BOOL MixerCloseDriver(void)
{
    return MixerClose();
}
static BOOL MixerSetupChannel(int nChannel, MIXERSOURCE *source, DWORD dwFlags)
{
    return MixerSetChannel(nChannel + 1, source, (dwFlags & MIXERFLAG_LOOP) ? 0 : 1, TRUE);
}
static BOOL MixerClearChannel(int nChannel)
{
    return MixerSetChannel(nChannel + 1, &_lava_wav[nChannel], 0, FALSE);
}
static BOOL MixerInitChannels(int nChannels)
{
    //MixerInit();
    return TRUE;
}
#define MixerStopPlay       MixerStop
#define MixerStartPlay      MixerStart
#endif

#undef  MixerOpenSource
#define MixerOpenSource     MixerOpenSource2
static BOOL MixerOpenSource2(char *szFileName, MIXERSOURCE *source, DWORD dwFlags)
{
    BOOL res = 0/*FALSE*/;
    if (source == 0)
    {
        return 0/*FALSE*/;
    }
#if _USE_DEVICE_TYPE == 0   //MJ6x88
    source->pos = 0;
    source->dwFlags = dwFlags;
#endif
    dwFlags &= MIXERFLAG_TYPEMASK;
    if (dwFlags == MIXERFLAG_MEMORY)
    {
        long fbase;
        long flen;
        FILE_P fp;
        fbase = 0;
        flen = 0;
        _cpu_1x();
        fp = fopen_rb(szFileName);
        if ((long)fp <= (long)FOPEN_ERROR)
        {
            if (_lava_pac_name != NULL)
            {
                fp = pac_open(_lava_pac_name, szFileName, &fbase, &flen, 0);  //返回偏移的基址
            }
            if ((long)fp <= (long)FOPEN_ERROR) goto RETURN2;
        }
        flen = (flen ? flen : flength(fp)) - 0x3A;   //debug:0x3A有待调整
        if (flen <= 0) goto RETURN;
        if (MIXER_SOURCE_BUF != 0)
        {
            MemFree(MIXER_SOURCE_BUF);
        }
        MIXER_SOURCE_BUF = MemAlloc(flen);
        if (MIXER_SOURCE_BUF == 0) goto RETURN;
        fseek(fp, 0x3A, SEEK_CUR);
        MIXER_SOURCE_LEN = fread(MIXER_SOURCE_BUF, 1, flen, fp);
    #if _USE_DEVICE_TYPE == 0   //MJ6x88
        source->hmf = 0;
        source->start_pos = 0;
        source->dwFlags |= MIXERFLAG_OPENED;
    #elif _USE_DEVICE_TYPE == 1 //BBK9288
        //MixerSourceOpen(source);
    #endif
        res = 1/*TRUE*/;
    RETURN:
        fclose(fp);
    RETURN2:
        _cpu_2x();
        return res;
    }
    return 0/*FALSE*/;
}

#undef  MixerCloseSource
#define MixerCloseSource    MixerCloseSource2
static BOOL MixerCloseSource2(MIXERSOURCE *source)
{
    BOOL res = 0/*FALSE*/;
    if (source != 0
    #if _USE_DEVICE_TYPE == 0   //MJ6x88
     && (source->dwFlags & MIXERFLAG_TYPEMASK) == MIXERFLAG_MEMORY
    #endif
    )
    {
    #if _USE_DEVICE_TYPE == 1 //BBK9288
        //MixerSourceClose(source);
    #endif
        if (MIXER_SOURCE_BUF != 0)
        {
            MemFree(MIXER_SOURCE_BUF);
            res = 1/*TRUE*/;
        }
        MIXER_SOURCE_BUF = 0;
        //memset(source, 0, sizeof(MIXERSOURCE));
    }
    return res;
}
#endif

static u32 calc_str_check(u8* str)
{
    u8 ch;
    u8 len;
    u8 xor;
    u16 crc16;
    len = 0;
    xor = 0x5A;
    while (ch = str[len])
    {
        xor ^= ch;
        len++;
    }
    crc16 = lava_Crc16(str, len);
    return (u32)crc16 << 16 | xor << 8 | len;
}

// 未知作用API, 用来做混单播放
//MIXERFLAG_SET:                无条件将音源映射到指定的频道中。 
//MIXERFLAG_SETWHENSILENCE:     当指定频道为空闲时才映射音源。 
//MIXERFLAG_SETWHENDIFF:        当指定频道为空闲或其他音源时，才映射本音源。 
long lava_SndPlay(long channel, addr arg)
{
#if _USE_SOUND != 0
    BOOL res = 0;
    int n = channel & 3;
    if (!System.SndIfEnd())
    {// mp3正在播放时无法混音
    }
    else if ((long)arg == 0)
    {// 0:关闭通道
        if (_lava_wav_mask & BIT(n))
        {
            _lava_wav_mask &= ~BIT(n);
            MixerClearChannel(n);
        }
        if ((_lava_wav_mask & 7) == 0)
        {
            _lava_wav_mask = 0;
            _lava_wav_check[0] = 0;
            _lava_wav_check[1] = 0;
            _lava_wav_check[2] = 0;
            MixerStopPlay();
            MixerCloseDriver();
            MixerCloseSource(&_lava_wav[0]);
            MixerCloseSource(&_lava_wav[1]);
            MixerCloseSource(&_lava_wav[2]);
            //
            _cpu_keep_mask &= ~BIT(1);
            if (!_cpu_2x_enabled)
            {
                if (_IS_6388())
                {
                    _cpu_init();
                    _cpu_2x();
                }
            }
        }
    }
    else if ((long)arg >= 0x100 && isprint(*arg))
    {// 文件名
        res = 1;
        if (!(_lava_wav_mask & 0x80))
        {
            if (!_cpu_2x_enabled)
            {
                if (_IS_6388())
                {
                    _cpu_restore();
                    _cpu_keep_mask |= BIT(1);
                }
            }
            res = MixerInitChannels(3);
            if (res)
            {
                _lava_wav_mask |= 0x80;
            }
        }
        if (res && !(_lava_wav_mask & 0x40))
        {
            WAVEFORMATEX pcmFormat;
            pcmFormat.cbSize = 0;
            pcmFormat.nChannels = 1;
            pcmFormat.nSamplesPerSec = 11025;
            pcmFormat.wBitsPerSample = 16;
            pcmFormat.wFormatTag = WAVE_FORMAT_PCM;
            res = MixerOpenDriver(&pcmFormat, 4096);
            if (res)
            {
                _lava_wav_mask |= 0x40;
            }
            //
            MixerStartPlay();//可能要先MixerSetupChannel
        }
        if (res)
        {
            u32 check;
            DWORD dwFlags;
            dwFlags = (channel & 0x80) ? MIXERFLAG_LOOP : 0;
        #if _USE_DEVICE_TYPE == 0   //MJ6x88
            dwFlags |= (channel & 0x40) ? MIXERFLAG_FILE : MIXERFLAG_MEMORY;
        #elif _USE_DEVICE_TYPE == 1 //BBK9288
            dwFlags |= MIXERFLAG_MEMORY;
        #endif
            check = calc_str_check(arg);
            if (_lava_wav_check[n] != check)
            {
                res = MixerOpenSource2(arg, &_lava_wav[n], dwFlags);
                if (res)
                {
                    _lava_wav_check[n] = check;
                }
            }
            if (res)
            {
                _lava_wav_mask |= BIT(n);
            #if _USE_DEVICE_TYPE == 0   //MJ6x88
                res = MixerSetupChannel(n, &_lava_wav[n], MIXERFLAG_SET); //MIXERFLAG_SETWHENSILENCE
            #elif _USE_DEVICE_TYPE == 1 //BBK9288
                res = MixerSetupChannel(n, &_lava_wav[n], dwFlags); //MIXERFLAG_SETWHENSILENCE
            #endif
            }
        }
    }
    return res ? 0xffffffff : 0;
#else
    return 0;
#endif
}

#if _USE_DEVICE_TYPE == 1
T_MODULE T_WORD TestWinProc(T_GUI_HWND hWnd, T_WORD message, T_GUI_WPARAM wParam, T_GUI_LPARAM lParam)
{
//  switch (message) 
//  {
//      case MSG_CLOSE:
//          fnGUI_DestroyMainWindow(hWnd);
//          fnGUI_PostQuitMessage(hWnd);
//          return 0;
//  }   

    return 0;//fnGUI_DefaultMainWinProc(hWnd, message, wParam, lParam);
}
#elif _USE_DEVICE_TYPE == 2
int test_wnd_proc(MSG* pmsg)
{
    int hdc;
    int gmode;
    switch (pmsg->id) {
        case MSG_ID_INIT:
            SetFocusWindow(pmsg->win);
            break;
        case MSG_ID_PAINT:
            /*hdc = BeginPaint(pmsg->win);
            Circle(hdc, 100, 100, 100);
            StrOutAt(hdc, "GDI string test.", 320, 288);
            EndPaint(pmsg->win, 0);*/
            break;
        case MSG_ID_QUIT:
            PostQuitMsg(pmsg->win);
            break;
        case MSG_ID_KEY:
            /*print_int(208, 288, pmsg->param);
            if (27 == pmsg->param) {// esc
                if (0 == Notify(pmsg->win, "Do you really want to exit?", 1))
                    DeleteWindow(pmsg->win);
                else
                    ClearScreen();
            }*/
            break;
        case MSG_ID_DESTROY:
            //DeleteWindow(pmsg->win);
            break;
        default:
            return DefMsgProc(pmsg);
    }
    return 0;
}
#endif
static void GUI_Init(void)
{
#if _USE_DEVICE_TYPE == 1
    static T_GUI_MainWinCreate  CreateInfo;
    CreateInfo.dwStyle        = WS_VISIBLE | WS_CAPTION;
    CreateInfo.dwExStyle      = WS_EX_NONE;
    CreateInfo.spCaption      = "AppDemo";
    CreateInfo.hMenu          = 0;
    CreateInfo.hIcon          = 0;
    CreateInfo.MainWindowProc = TestWinProc;
    CreateInfo.lx             = 0;
    CreateInfo.ty             = 0;
    CreateInfo.rx             = 80;
    CreateInfo.by             = 80;
    CreateInfo.iBkColor       = COLOR_LIGHTWHITE;
    CreateInfo.dwAddData      = 0;
    CreateInfo.hHosting       = HWND_DESKTOP;
    hMainWnd = fnGUI_CreateMainWindow(&CreateInfo);
    if (hMainWnd != 0)
    {
        fnGUI_SetTimer(hMainWnd, 2, 0);
    }
    //
    fnGUI_EmptyMessages(HWND_DESKTOP);
#elif _USE_DEVICE_TYPE == 2
    hMainWnd = RegisterWindow(0, 0, 480, 320, 8, test_wnd_proc, 0);
#endif
}

static void GUI_DeInit(void)
{
#if _USE_DEVICE_TYPE == 1
    if (hMainWnd != 0)
    {
        fnGUI_KillTimer(hMainWnd, 2);
        fnGUI_ThrowAwayMessages(hMainWnd);
        fnGUI_MainWindowCleanup(hMainWnd);
        fnGUI_DestroyMainWindow(hMainWnd);
    }
#elif _USE_DEVICE_TYPE == 2
    if (hMainWnd != 0)
    {
        DeleteWindow(hMainWnd);
    }
#endif

}

#if 0
#define _DISP_FREE_MEM
long free_mem(int mode)
{
    long size;
    long total;
    void* p[32];
    int lev;
    lev = 0;
    total = 0;
    memset(p, 0, sizeof(p));
    size = 16 * 1024 * 1024;
    total = 0;
    if (mode == 0)
    {
        do
        {
            while ((p[lev] = lava_malloc(size)) != NULL)
            {
                total += size;
                lev++;
            }
            size /= 2;
        } while (size > 1024);
        while (--lev >= 0)
        {
            lava_free(p[lev]);
        }
    }
    else
    {
        do
        {
            if ((p[0] = lava_malloc(total + size)) != 0)
            {
                lava_free(p[0]);
                total += size;
            }
            size /= 2;
        } while (size > 1024);
    }
    return total;
}

void disp_free_mem(void)
{
    char buf[32];
    sprintf(buf, "总计剩余ram:%d", free_mem(0));
    TextOut(0, 0, buf, 0x41);
    sprintf(buf, "连续剩余ram:%d", free_mem(1));
    TextOut(0, 16, buf, 0x41);
    getchar();
}
#endif

#if 0
static void test_snd(void)
{
    long length;
    char fp;
    fp = lava_fopen("/同步声音/大姐姐.mp3", "rb");
    System.SndOpen();
    length = lava_fseek(fp, 0, SEEK_END) - 2;
    lava_fseek(fp, 2, SEEK_SET);
    System.SndPlayFile(fp, length, 0x18007);
    lava_fseek(fp, length / 2, SEEK_SET);
    while (CheckKey(27) == 0)
    {
        //System.SndGetPlay();
        AUDIOSTATUS v;
        if (_lava_snd && _lava_snd_fid && AudioGetStatus(_lava_snd, &v))
        {
            Locate(0, 0);
            printf("%d/%d\n%d", v.CurrentTime, v.TotalTime, System.SndGetPlay());
        }
        if (System.SndIfEnd())
        {
            break;
        }
        Delay(4);
    }// end for(;;)
    System.SndStop();
    System.SndClose();
    lava_fclose(fp);
}
#endif

u32 _get_file_datetime(char* fname)
{
    DSTAT* dir;
    int len;
    u32 datetime;
    datetime = (u8)rand() | (u8)rand() << 8 | (u32)(u8)rand() << 16 | (u32)(u8)rand() << 24;
    len = strlen(fname);
    dir = GetFirst();
    while ((dir = GetNext()) != NULL)
    {
        if (strncmp(dir->lfname, fname, len) == 0)
        {
            datetime = (u32)dir->fcrdate << 16 | dir->fcrtime;
            break;
        }
    }
    DirClose();
    return datetime;
}

static void test(void)
{
    /*char filename[128];
    u32 res;
    int y;
    int fd;
    ChDir("/");
    for (;;)
    {
        if (!FileList(filename))
        {
            ChDir("..");
            continue;
        }
        if (!ChDir(filename))
        {// 是文件
            break;
        }
    }
    TextOut(0, 0, filename, 0x41);
    getchar();*/
    /*fd = fsdopen(_DIR_FILTER);
    do
    {
        ClearScreen();
        for (y = 0; y < 80 - 13; y = y + 13)
        {
            res = fsdread(fd, buf);
            if (res == 0) break;
            TextOut(0, y, hex8(res), 1); TextOut(16, y, hex8(buf[0x12]), 1); TextOut(32, y, buf, 1);
        }
        Refresh();
        getchar();
    } while (res);
    if (fd != 0)
    {
        fsdclose(fd);
    }*/
    /*SetScreen(1);
    for (;;)
    {
        printf("%d, ", msg_ch);
        if (getchar() == 27) break;
    }*/
    /*char buf[256];
    int n = 0;
    T_GUI_Msg Msg;
    SetScreen(1);
    memset(buf, 0, sizeof(buf));
    //while (fnGUI_GetMessage(&Msg, hMainWnd))
    for (;;)
    {
        //fnGUI_TranslateMessage(&Msg);
        //fnGUI_DispatchMessage(&Msg);
        //fnGUI_ScanKeyForGameComboKeys(buf);
        //if (Msg.message && Msg.message != MSG_TIMER)
        {
            //printf("%d:%x, %x, %x\n", n++, Msg.message, Msg.wParam, Msg.lParam);
            //printf("%d:%02x %02x %02x %02x %02x %02x\n", n++, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5]);
            Locate(0, 0);
            printf("A:%02x %02x %02x %02x %02x %02x\n"
                ,*(u8*)0x402C1, *(u8*)0x402C4, *(u8*)0x402D1, *(u8*)0x402D5, *(u8*)0x402D9, *(u8*)0x402DD
                );
            printf("B:%02x %02x %02x %02x %02x %02x\n"
                ,*(u8*)0x402C2, *(u8*)0x402C5, *(u8*)0x402D2, *(u8*)0x402D6, *(u8*)0x402DA, *(u8*)0x402DE
                );
            Delay(1);
            if (!(*(u8*)0x402C4 & 0x10))
            {
                break;
            }
            //Msg.message = 0;
        }
    }*/
}
#if _USE_DEVICE_TYPE == 0
APP_DLL UINT32 GuiMain(UINT32 hInstance, UINT32 hPrev, UINT8* pCmdLine, INT nCmdShow)
#elif _USE_DEVICE_TYPE == 1
int App_Main(void)
#else
int main  (void)//多加空格避免被批处理查找到当作主文件
#endif
{
    GUI_Init();
    lava_init();
#ifdef  _USE_COPY_FILES
    copy_files();
#endif
    if (setjmp(_jmp_buf) == 0)
    {
        test();
        //test_snd();
        {
            #ifdef  _DISP_FREE_MEM
            disp_free_mem();
            #endif
            lava_main();
            #ifdef  _DISP_FREE_MEM
            disp_free_mem();
            #endif
        }
        lava_exit(0x5288);  //lava_exit(0);
    }
    GUI_DeInit();
#if _USE_DEVICE_TYPE == 0
    return QUIT_NORMAL;
#else
    return 0;
#endif
}
