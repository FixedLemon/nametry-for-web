/*
 * ww_shim.c - WonderWitch / FreyaOS runtime for the browser build of Nametry.
 *
 * Emulates the parts of the WonderSwan Color hardware and the WonderWitch
 * libraries that the game uses:
 *   - two 32x32 tile screens, 128 sprites, sprite window, 4-color palettes
 *   - key input, the 75.47Hz tick counter and sys_wait()
 *   - the SoundIL driver (forwarded to sound.js)
 *   - the /ram0 file used for the high score table (stored in localStorage)
 */
#include <emscripten.h>
#include "ww.h"
#include "resource.h"
#include "il_sound.h"
#include "fcntl.h"

#undef stat
#undef open
#undef lseek
#undef read
#undef write
#undef close
#undef creat
#undef fs_setinfo

#define LCD_W 224
#define LCD_H 144

/* ------------------------------------------------------------------ */
/* random numbers (LSI-C compatible range)                            */
/* ------------------------------------------------------------------ */
static unsigned long rand_state = 1;
int ww_rand(void) {
  rand_state = rand_state * 1103515245UL + 12345UL;
  return (int)((rand_state >> 16) & 0x7fff);
}
void ww_srand(unsigned int seed) { rand_state = seed; }

/* ------------------------------------------------------------------ */
/* timing                                                             */
/* ------------------------------------------------------------------ */
EM_JS(double, js_tick_now, (void), {
  return performance.now() * (12000 / 159) / 1000;   /* 75.47 ticks/s */
});

unsigned long sys_get_tick_count(void) {
  return (unsigned long)js_tick_now();
}

/* Wait until the tick counter has advanced `ticks` times, like the BIOS. */
void sys_wait(unsigned int ticks) {
  double now = js_tick_now();
  double target = (double)((unsigned long)now + ticks);
  double ms = (target - now) * 1000.0 / (12000.0 / 159.0);
  emscripten_sleep(ms > 0 ? (unsigned int)(ms + 0.5) : 0);
}

EM_JS(void, js_exit, (void), { if (Module.onGameExit) Module.onGameExit(); });
void bios_exit(void) { js_exit(); }

/* ------------------------------------------------------------------ */
/* keys                                                               */
/* ------------------------------------------------------------------ */
EM_JS(int, js_keys, (void), { return Module.readKeys ? Module.readKeys() : 0; });
int key_press_check(void) { return js_keys(); }

/* ------------------------------------------------------------------ */
/* display state                                                      */
/* ------------------------------------------------------------------ */
static WORD screen_map[2][32 * 32];
static WORD tile_data[512][8];       /* 2bpp, one word per row */
static WORD palette[16][4];          /* 0x0RGB */
static struct { WORD attr; BYTE x, y; } sprite[128];
static int spr_first = 0, spr_count = 0;
static int win_x = 0, win_y = 0, win_w = 0, win_h = 0;
static unsigned int disp_ctl = 0;
static int scroll_x[2], scroll_y[2];

void lcd_set_segments(unsigned int segs) { (void)segs; }
void lcd_set_color(unsigned int c0, unsigned int c1) { (void)c0; (void)c1; }
void display_control(unsigned int ctl) { disp_ctl = ctl; }
void screen_set_scroll(int s, int x, int y) { scroll_x[s & 1] = x; scroll_y[s & 1] = y; }

void screen_fill_char(int s, int x, int y, int w, int h, unsigned int ch) {
  int i, j;
  for (i = y; i < y + h; i++)
    for (j = x; j < x + w; j++)
      screen_map[s & 1][(i & 31) * 32 + (j & 31)] = (WORD)ch;
}

void screen_set_char(int s, int x, int y, int w, int h, const void *data) {
  const int *d = (const int *)data;
  int i, j;
  for (i = y; i < y + h; i++)
    for (j = x; j < x + w; j++)
      screen_map[s & 1][(i & 31) * 32 + (j & 31)] = (WORD)*d++;
}

void font_set_colordata(int index, int count, const unsigned short *data) {
  int i, r;
  for (i = 0; i < count; i++)
    for (r = 0; r < 8; r++)
      tile_data[(index + i) & 511][r] = *data++;
}

void palette_set_color(int pal, unsigned int color) { (void)pal; (void)color; }

void sprite_set_range(int first, int count) { spr_first = first; spr_count = count; }
void sprite_set_location(int i, int x, int y) {
  sprite[i & 127].x = (BYTE)x;
  sprite[i & 127].y = (BYTE)y;
}
void sprite_set_char(int i, unsigned int attr) { sprite[i & 127].attr = (WORD)attr; }
unsigned int sprite_get_char(int i) { return sprite[i & 127].attr; }
void sprite_set_window(int x, int y, int w, int h) { win_x = x; win_y = y; win_w = w; win_h = h; }

int wwc_get_hardarch(void) { return HARDARCH_WSC; }
void wwc_set_color_mode(int mode) { (void)mode; }
void wwc_palette_set_color(int pal, int idx, unsigned int color) {
  palette[pal & 15][idx & 3] = (WORD)(color & 0x0fff);
}

/* ------------------------------------------------------------------ */
/* renderer                                                           */
/* ------------------------------------------------------------------ */
static unsigned int framebuffer[LCD_W * LCD_H];

/* color index of pixel (px,py) of a tile, honoring flips */
static int tile_pixel(WORD attr, int px, int py) {
  WORD row;
  int bit;
  if (attr & 0x8000) py = 7 - py;
  if (attr & 0x4000) px = 7 - px;
  row = tile_data[attr & 0x1ff][py];
  bit = 7 - px;
  return ((row >> bit) & 1) | (((row >> (bit + 8)) & 1) << 1);
}

/* In 4-color mode, color 0 of palettes 4-7 / 12-15 is transparent. */
#define TRANSPARENT(pal, c) ((c) == 0 && ((pal) & 4))

static void draw_screen_line(int s, int y, WORD *line) {
  int x;
  int sy = (y + scroll_y[s]) & 255;
  for (x = 0; x < LCD_W; x++) {
    int sx = (x + scroll_x[s]) & 255;
    WORD attr = screen_map[s][(sy >> 3) * 32 + (sx >> 3)];
    int pal = (attr >> 9) & 15;
    int c = tile_pixel(attr, sx & 7, sy & 7);
    if (!TRANSPARENT(pal, c)) line[x] = palette[pal][c];
  }
}

static void draw_sprite_line(int y, WORD *line, int front) {
  int list[32];
  int n = 0, i, k;
  /* hardware limit: 32 sprites per line, lowest index first */
  for (i = spr_first; i < spr_first + spr_count && i < 128 && n < 32; i++) {
    int sy = sprite[i].y;
    if (sy > 248) sy -= 256;
    if (y >= sy && y < sy + 8) list[n++] = i;
  }
  /* draw lowest priority (highest index) first */
  for (k = n - 1; k >= 0; k--) {
    WORD attr;
    int sx, sy, pal, x;
    i = list[k];
    attr = sprite[i].attr;
    if (((attr & 0x2000) != 0) != front) continue;
    sx = sprite[i].x; if (sx > 248) sx -= 256;
    sy = sprite[i].y; if (sy > 248) sy -= 256;
    pal = 8 + ((attr >> 9) & 7);
    for (x = 0; x < 8; x++) {
      int px = sx + x, c;
      if (px < 0 || px >= LCD_W) continue;
      if (disp_ctl & 0x08) {
        int inside = px >= win_x && px < win_x + win_w &&
                     y >= win_y && y < win_y + win_h;
        /* bit 12 set: draw outside the window only, else inside only */
        if ((attr & 0x1000) ? inside : !inside) continue;
      }
      c = tile_pixel(attr, x, y - sy);
      if (!TRANSPARENT(pal, c)) line[px] = palette[pal][c];
    }
  }
}

EMSCRIPTEN_KEEPALIVE unsigned int *ww_render(void) {
  WORD line[LCD_W];
  int x, y;
  for (y = 0; y < LCD_H; y++) {
    WORD back = palette[0][0];
    for (x = 0; x < LCD_W; x++) line[x] = back;
    if (disp_ctl & 0x01) draw_screen_line(SCREEN1, y, line);
    if (disp_ctl & 0x04) draw_sprite_line(y, line, 0);
    if (disp_ctl & 0x02) draw_screen_line(SCREEN2, y, line);
    if (disp_ctl & 0x04) draw_sprite_line(y, line, 1);
    for (x = 0; x < LCD_W; x++) {
      WORD c = line[x];
      unsigned int r = ((c >> 8) & 15) * 17, g = ((c >> 4) & 15) * 17, b = (c & 15) * 17;
      framebuffer[y * LCD_W + x] = 0xff000000u | (b << 16) | (g << 8) | r;
    }
  }
  return framebuffer;
}

/* ------------------------------------------------------------------ */
/* resources and SoundIL                                              */
/* ------------------------------------------------------------------ */
/* Same order as "resource:" in nametry.cf */
static res_t resource_area[] = {
  { RESID, RESID_MUSIC, 1, 0 },   /* gov_bgm  */
  { RESID, RESID_MUSIC, 1, 1 },   /* game_bgm */
  { RESID, RESID_MUSIC, 1, 2 },   /* rank_bgm */
  { RESID, RESID_SE,    1, 0 },   /* ntr_se   */
  { RESID, RESID_ICON,  1, 0 },   /* ntr_icon */
  { 0, 0, 0, 0 },
};
void *_resource = resource_area;

EM_JS(void, js_bgm_play, (int id, int loop), { Module.sound && Module.sound.bgmPlay(id, loop); });
EM_JS(void, js_bgm_stop, (void), { Module.sound && Module.sound.bgmStop(); });
EM_JS(void, js_bgm_fadeout, (void), { Module.sound && Module.sound.bgmFadeout(); });
EM_JS(int,  js_bgm_check, (void), { return Module.sound ? Module.sound.bgmCheck() : 0; });
EM_JS(void, js_se_play, (int n), { Module.sound && Module.sound.sePlay(n); });
EM_JS(void, js_se_stop, (void), { Module.sound && Module.sound.seStop(); });
EM_JS(int,  js_se_check, (void), { return Module.sound ? Module.sound.seCheck() : 0; });

static void snd_nop(void) {}
static void snd_set_instrument(void *inst, WORD type) { (void)inst; (void)type; }
static void snd_bgm_play(void *bgm, WORD mode) { js_bgm_play(((res_t *)bgm)->id, mode == PLAY_LOOP); }
static int  snd_bgm_check(void) { return js_bgm_check(); }
/* num == -1 registers the SE table without playing */
static void snd_se_play(void *se, int num) { (void)se; if (num >= 0) js_se_play(num); }
static int  snd_se_check(void) { return js_se_check(); }

int ww_open_sound_il(SoundIL *il) {
  il->_sounddrv_init = snd_nop;
  il->_sounddrv_release = snd_nop;
  il->_sound_open = snd_nop;
  il->_sound_close = js_bgm_stop;
  il->_set_instrument = snd_set_instrument;
  il->_bgm_play = snd_bgm_play;
  il->_bgm_stop = js_bgm_stop;
  il->_bgm_fadeout = js_bgm_fadeout;
  il->_bgm_check = snd_bgm_check;
  il->_se_play = snd_se_play;
  il->_se_play_n = js_se_play;
  il->_se_stop = js_se_stop;
  il->_se_check = snd_se_check;
  return E_FS_SUCCESS;
}

/* ------------------------------------------------------------------ */
/* file system: a single open file at a time, persisted to localStorage */
/* ------------------------------------------------------------------ */
/* localStorage may be unavailable (privacy settings, sandboxed pages):
   then keep the file in memory for this session only. */
EM_JS(const char *, js_storage_init, (void), {
  if (!Module.wwStore) {
    var mem = {};
    Module.wwStore = {
      get: function (k) {
        try { return localStorage.getItem(k); } catch (e) { return mem.hasOwnProperty(k) ? mem[k] : null; }
      },
      set: function (k, v) {
        mem[k] = v;
        try { localStorage.setItem(k, v); } catch (e) {}
      }
    };
  }
  return 0;
});
EM_JS(int, js_file_size, (const char *path), {
  var v = Module.wwStore.get('nametry:' + UTF8ToString(path));
  return v === null ? -1 : v.length / 2;
});
EM_JS(void, js_file_load, (const char *path, unsigned char *buf, int len), {
  var v = Module.wwStore.get('nametry:' + UTF8ToString(path)) || "";
  for (var i = 0; i < len && i * 2 < v.length; i++)
    HEAPU8[buf + i] = parseInt(v.substr(i * 2, 2), 16);
});
EM_JS(void, js_file_store, (const char *path, const unsigned char *buf, int len), {
  var s = "";
  for (var i = 0; i < len; i++) s += (HEAPU8[buf + i] | 0x100).toString(16).substr(1);
  Module.wwStore.set('nametry:' + UTF8ToString(path), s);
});

#define FILE_MAX 1024
static char file_path[64];
static unsigned char file_buf[FILE_MAX];
static int file_len, file_pos, file_open, file_dirty;

int ww_stat(const char *path, struct stat *st) {
  int size = js_file_size(path);
  if (size < 0) return E_FS_FILE_NOT_FOUND;
  st->size = size;
  return E_FS_SUCCESS;
}

int ww_creat(const char *path, int mode, int size) {
  (void)mode; (void)size;
  js_file_store(path, file_buf, 0);
  return E_FS_SUCCESS;
}

int ww_fs_setinfo(const char *path, const char *info) { (void)path; (void)info; return E_FS_SUCCESS; }

int ww_open(const char *path, int flags, int mode) {
  int size = js_file_size(path);
  (void)flags; (void)mode;
  if (size < 0 || file_open) return -1;
  if (size > FILE_MAX) size = FILE_MAX;
  strncpy(file_path, path, sizeof(file_path) - 1);
  js_file_load(path, file_buf, size);
  file_len = size; file_pos = 0; file_open = 1; file_dirty = 0;
  return 3;
}

long ww_lseek(int fd, long off, int whence) {
  (void)fd;
  if (whence == 1) off += file_pos;
  else if (whence == 2) off += file_len;
  if (off < 0) off = 0;
  if (off > FILE_MAX) off = FILE_MAX;
  file_pos = (int)off;
  return off;
}

int ww_read(int fd, void *buf, int len) {
  (void)fd;
  if (len > file_len - file_pos) len = file_len - file_pos;
  if (len < 0) len = 0;
  memcpy(buf, file_buf + file_pos, len);
  file_pos += len;
  return len;
}

int ww_write(int fd, const void *buf, int len) {
  (void)fd;
  if (len > FILE_MAX - file_pos) len = FILE_MAX - file_pos;
  memcpy(file_buf + file_pos, buf, len);
  file_pos += len;
  if (file_pos > file_len) file_len = file_pos;
  file_dirty = 1;
  return len;
}

int ww_close(int fd) {
  (void)fd;
  if (file_open && file_dirty) js_file_store(file_path, file_buf, file_len);
  file_open = 0;
  return 0;
}

/* ------------------------------------------------------------------ */
/* entry point                                                        */
/* ------------------------------------------------------------------ */
extern int savePrefs();
void nametry_main(int argc, char *argv[]);

/* Called by the page when it is hidden or closed, so scores survive
   without quitting from the title screen. */
EMSCRIPTEN_KEEPALIVE void ww_save(void) { savePrefs(); }

int main(void) {
  static char *argv[] = { "nametry", 0 };
  js_storage_init();
  nametry_main(1, argv);
  return 0;
}
