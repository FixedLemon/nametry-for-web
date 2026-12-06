/*
 * fcntl.h - FreyaOS file API used by prefmng.c, mapped to localStorage.
 */
#ifndef WW_FCNTL_H
#define WW_FCNTL_H
#include "ww.h"

#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define FMODE_W 0x02
#define FMODE_R 0x04

struct stat { long size; };

int  ww_stat(const char *path, struct stat *st);
int  ww_open(const char *path, int flags, int mode);
long ww_lseek(int fd, long off, int whence);
int  ww_read(int fd, void *buf, int len);
int  ww_write(int fd, const void *buf, int len);
int  ww_close(int fd);
int  ww_creat(const char *path, int mode, int size);
int  ww_fs_setinfo(const char *path, const char *info);

#define stat(p, s)          ww_stat(p, s)
#define open                ww_open
#define lseek               ww_lseek
#define read                ww_read
#define write               ww_write
#define close               ww_close
#define creat               ww_creat
#define fs_setinfo          ww_fs_setinfo
#endif
