/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#ifndef CYM_RETRO_TARGET_LAYOUT_H
#define CYM_RETRO_TARGET_LAYOUT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {int x,y,w,h;} retro_rect;
typedef struct {retro_rect view,button[10];} retro_layout;
bool retro_rect_overlap(retro_rect,retro_rect);
bool retro_target_layout(int,int,retro_layout *);
unsigned retro_target_keys(const retro_layout *,const int *,const int *,unsigned);
uint16_t retro_target_color(unsigned);
bool retro_target_scale(const retro_layout *,const uint8_t *,uint16_t *,size_t);
#endif
