/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#ifndef CYM_RETRO_TARGET_H
#define CYM_RETRO_TARGET_H
#include <stdbool.h>
/* All UI entry/touch/stop calls are main/LVGL-owner only. File/core work is not. */
void retro_target_configure(const char *(*launch)(const char *),void (*back)(void));
void retro_target_browser(void);
void retro_target_boot(const char *,bool,void (*home)(void));
void retro_target_screen_stop(void);
bool retro_target_exclusive(void);
bool retro_target_active(void);
bool retro_target_touch_snapshot(const int *,const int *,unsigned);
#endif
