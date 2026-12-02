/* CYM game integration; GPL-2.0-or-later. See LICENSE.engine and NOTICE.md. */
#ifndef CYM_GAME_MODE_H
#define CYM_GAME_MODE_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef enum { GAME_NORMAL=0, GAME_DOOM=1, GAME_ARDUBOY=2, GAME_RETRO=3 } game_mode;
typedef struct { uint32_t magic, version_mode, check; } game_intent;
/* Separate bounded selection key. Never a path or ROM blob. Zero padding is
 * covered by integrity, and validation rejects hidden trailing data. */
#define GAME_SELECTION_NAME_BYTES 96
 typedef struct { uint32_t version; char name[GAME_SELECTION_NAME_BYTES]; uint32_t check; } game_selection;
bool game_selection_make(game_selection *,const char *);
bool game_selection_valid(const game_selection *);
typedef enum { GAME_ABSENT, GAME_FOUND, GAME_READ_FAULT } game_read;
typedef struct {
 void *ctx;
 game_read (*read)(void *,game_intent *);
 bool (*set)(void *,const game_intent *);
 bool (*erase)(void *);
 bool (*commit)(void *);
} game_mode_io;
bool game_mode_record(const game_mode_io *,game_mode);
game_mode game_mode_consume(const game_mode_io *,bool supported,bool software_reset,bool boot_held);
#endif
