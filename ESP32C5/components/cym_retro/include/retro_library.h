/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#ifndef CYM_RETRO_LIBRARY_H
#define CYM_RETRO_LIBRARY_H
#include "retro_core.h"
#include <stdio.h>
#ifndef RETRO_SD_ROOT
#define RETRO_SD_ROOT "/sdcard/retro/gb"
#endif
#define RETRO_PAGE_SIZE 8
#define RETRO_NAME_BYTES 96
typedef struct {char names[RETRO_PAGE_SIZE][RETRO_NAME_BYTES];unsigned count;bool more;} retro_library_page;
/* Worker-only I/O. Native POSIX tests do not qualify target SD/VFS. Target must
 * supply RETRO_SD_ROOT. Directory pages do not promise snapshot consistency. */
retro_result retro_library_list(const char *,unsigned,retro_library_page *,bool (*)(void *),void *);
retro_result retro_library_open(const char *,const char *,FILE **);
#endif
