/*
 * ww.h - WonderWitch / FreyaOS compatibility layer for the browser build.
 *
 * This header is force-included (emcc -include ww.h) into every original
 * source file so that the unmodified Nametry sources compile with clang.
 */
#ifndef WW_SHIM_H
#define WW_SHIM_H

#include <stdlib.h>
#include <string.h>

/* 8086 memory model keywords: meaningless on wasm */
#define far
#define near

typedef unsigned char  BYTE;
typedef unsigned short WORD;
typedef unsigned long  DWORD;

/*
 * LSI-C's rand() returns 0..32767. The game computes
 * ((long)rand() * N) / (RAND_MAX + 1), which would overflow a 32-bit long
 * with emscripten's 31-bit rand(), so replace it with a 15-bit generator.
 */
#undef RAND_MAX
#define RAND_MAX 32767
int  ww_rand(void);
void ww_srand(unsigned int seed);
#define rand  ww_rand
#define srand ww_srand

/* ---- system (sys/bios.h) ---- */
unsigned long sys_get_tick_count(void);
void sys_wait(unsigned int ticks);
void bios_exit(void);

/* ---- keys ---- */
#define KEY_START  0x0002
#define KEY_A      0x0004
#define KEY_B      0x0008
#define KEY_UP1    0x0010
#define KEY_RIGHT1 0x0020
#define KEY_DOWN1  0x0040
#define KEY_LEFT1  0x0080
#define KEY_UP2    0x0100
#define KEY_RIGHT2 0x0200
#define KEY_DOWN2  0x0400
#define KEY_LEFT2  0x0800
#define KEY_X1 KEY_UP1
#define KEY_X2 KEY_RIGHT1
#define KEY_X3 KEY_DOWN1
#define KEY_X4 KEY_LEFT1
#define KEY_Y1 KEY_UP2
#define KEY_Y2 KEY_RIGHT2
#define KEY_Y3 KEY_DOWN2
#define KEY_Y4 KEY_LEFT2
int key_press_check(void);

/* ---- display ---- */
#define SCREEN1 0
#define SCREEN2 1

#define HARDARCH_WS  0
#define HARDARCH_WSC 1
#define COLOR_MODE_GRAYSCALE 0x00
#define COLOR_MODE_4COLOR    0x80
#define COLOR_MODE_16COLOR   0xC0

void lcd_set_segments(unsigned int segs);
void lcd_set_color(unsigned int c0, unsigned int c1);
void display_control(unsigned int ctl);
void screen_set_scroll(int screen, int x, int y);
void screen_fill_char(int screen, int x, int y, int w, int h, unsigned int ch);
/* data is an array of the platform's int (16-bit on WonderWitch) */
void screen_set_char(int screen, int x, int y, int w, int h, const void *data);
void font_set_colordata(int index, int count, const unsigned short *data);
void palette_set_color(int pal, unsigned int color);
void sprite_set_range(int first, int count);
void sprite_set_location(int i, int x, int y);
void sprite_set_char(int i, unsigned int attr);
unsigned int sprite_get_char(int i);
void sprite_set_window(int x, int y, int w, int h);

/* ---- WonderSwan Color (sys/libwwc.h) ---- */
int  wwc_get_hardarch(void);
void wwc_set_color_mode(int mode);
void wwc_palette_set_color(int pal, int idx, unsigned int color);

/* ---- file system return codes ---- */
#define E_FS_SUCCESS        0
#define E_FS_ERROR          0x8000
#define E_FS_FILE_NOT_FOUND 0x8003

#endif
