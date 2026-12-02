/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#ifndef CYM_RETRO_SESSION_H
#define CYM_RETRO_SESSION_H
#include "retro_core.h"
typedef enum {RETRO_EMPTY,RETRO_LOADING,RETRO_RUNNING,RETRO_PAUSED,RETRO_STOPPING,RETRO_RETAINED} retro_phase;
/* Single worker contract. Target allocate MUST use PSRAM-only caps and enforce
 * free/largest/reserve budget. read is exact bounded transfer of <=4096 bytes;
 * close always releases the stream, even when reporting an I/O error.
 * audio borrows frame PCM only until drain confirms every consumer quiescent.
 * This interface does not claim target tasks/DMA/codec are implemented. */
typedef struct {
 void *ctx;
 void *(*allocate)(void *,size_t);
 void (*release)(void *,void *);
 bool (*read)(void *,void *,size_t);
 bool (*close)(void *);
 bool (*cooperate)(void *);
 bool (*audio)(void *,const int16_t *,size_t);
 bool (*drain)(void *);
} retro_session_io;
typedef struct {
 retro_session_io io;
 retro_phase phase;
 uint8_t *rom;
 void *state;
 retro_core *core;
 bool stop_requested;
} retro_session;
void retro_session_init(retro_session *,const retro_session_io *);
retro_result retro_session_load(retro_session *,size_t);
retro_result retro_session_tick(retro_session *,unsigned);
void retro_session_pause(retro_session *,bool);
void retro_session_request_stop(retro_session *);
retro_result retro_session_stop(retro_session *);
#endif
