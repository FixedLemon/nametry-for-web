/*
 * resource.h - FreyaOS resource records, as walked by soundmng.c.
 * The shim builds a fake resource area (see ww_shim.c) whose entries are
 * 16 bytes long (size == 1 paragraph) and carry the id of the MML data.
 */
#ifndef WW_RESOURCE_H
#define WW_RESOURCE_H
#include "ww.h"

#define RESID       0x5246   /* "FR" */
#define RESID_MUSIC 1
#define RESID_SE    2
#define RESID_ICON  3

typedef struct {
  WORD magic;
  WORD type;
  WORD size;   /* in 16-byte paragraphs */
  WORD id;
  BYTE pad[8];
} res_t;

typedef res_t res_music_t;
typedef res_t res_se_t;

extern void far *_resource;
#endif
