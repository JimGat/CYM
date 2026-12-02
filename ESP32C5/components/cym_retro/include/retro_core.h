/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#ifndef CYM_RETRO_CORE_H
#define CYM_RETRO_CORE_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
typedef struct retro_core retro_core;
typedef enum {RETRO_OK=0,RETRO_INVALID,RETRO_UNSUPPORTED,RETRO_MEMORY,RETRO_CANCELLED,RETRO_ENGINE} retro_result;
enum {RETRO_A=1,RETRO_B=2,RETRO_SELECT=4,RETRO_START=8,RETRO_RIGHT=16,RETRO_LEFT=32,RETRO_UP=64,RETRO_DOWN=128};
retro_result retro_validate(const uint8_t *header,size_t header_bytes,size_t file_bytes);
size_t retro_core_bytes(void);
/* Caller owns immutable ROM and state storage until close on SAME worker.
 * Both must be admitted PSRAM on target. No hidden allocations/fallback. */
retro_result retro_core_open(retro_core **out,void *storage,size_t storage_bytes,const uint8_t *rom,size_t rom_bytes);
retro_result retro_core_frame(retro_core *,unsigned keys,bool (*cooperate)(void *),void *);
const uint8_t *retro_core_pixels(const retro_core *);
size_t retro_core_pcm(const retro_core *,const int16_t **);
uint8_t retro_core_peek(retro_core *,uint16_t);
void retro_core_close(retro_core *);
#endif
