/*
 * il_sound.h - replacement for the SoundIL driver header.
 *
 * Same interface as the original (Freya sound IL driver definitions),
 * but the driver functions are provided by the browser shim, which plays
 * the original MML data through the Web Audio API.
 */
#ifndef _IL_SOUND_H_
#define _IL_SOUND_H_
#include "ww.h"

typedef struct { int dummy; } IL;

typedef struct {
    IL super;
    void (*_sounddrv_init)(void);
    void (*_sounddrv_release)(void);
    void (*_sound_open)(void);
    void (*_sound_close)(void);
    void (*_set_instrument)(void *inst, WORD type);
    void (*_bgm_play)(void *bgm, WORD mode);
    void (*_bgm_stop)(void);
    void (*_bgm_fadeout)(void);
    int  (*_bgm_check)(void);
    void (*_se_play)(void *se, int num);
    void (*_se_play_n)(int num);
    void (*_se_stop)(void);
    int  (*_se_check)(void);
} SoundIL;

#define PLAY_SINGLE 0
#define PLAY_LOOP 1

/* soundmng.c defines "static SoundIL soundIL;" and calls through it */
#define sounddrv_init     soundIL._sounddrv_init
#define sounddrv_release  soundIL._sounddrv_release
#define sound_open        soundIL._sound_open
#define sound_close       soundIL._sound_close
#define set_instrument    soundIL._set_instrument
#define bgm_play          soundIL._bgm_play
#define bgm_stop          soundIL._bgm_stop
#define bgm_fadeout       soundIL._bgm_fadeout
#define bgm_check         soundIL._bgm_check
#define se_play           soundIL._se_play
#define se_play_n         soundIL._se_play_n
#define se_stop           soundIL._se_stop
#define se_check          soundIL._se_check

int ww_open_sound_il(SoundIL *il);
#define open_sound_il(p) ww_open_sound_il(p)

#endif
