/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat
 * Single-worker portable DMG adapter. No task, I/O, allocator or target HAL.
 * Upstream fatal callbacks unwind ONLY inside live owner call boundaries.
 */
#include "retro_core.h"
#include <string.h>
#include <setjmp.h>
#include "minigb_apu.h"
static uint8_t audio_read(uint16_t);
static void audio_write(uint16_t,uint8_t);
#define ENABLE_SOUND 1
#define PEANUT_GB_12_COLOUR 0
#include "peanut_gb.h"
struct retro_core {
 struct gb_s gb;
 struct minigb_apu_ctx apu;
 const uint8_t *rom;
 uint8_t pixels[160*144];
 audio_sample_t stereo[(22050u*70224u/4194304u)*2u];
 int16_t mono[22050u*70224u/4194304u];
 jmp_buf boundary;
 bool open;
};
/* Peanut APU callbacks lack context. This transient pointer is set only within
 * single-owner open/frame/peek, never from UI/ISR/audio tasks. */
static retro_core *executing;
static uint8_t audio_read(uint16_t addr){return minigb_apu_audio_read(&executing->apu,addr);}
static void audio_write(uint16_t addr,uint8_t v){minigb_apu_audio_write(&executing->apu,addr,v);}
static uint8_t rom_read(struct gb_s *g,uint_fast32_t addr){retro_core *c=g->direct.priv;return addr<32768?c->rom[addr]:255;}
static uint8_t ram_read(struct gb_s *g,uint_fast32_t a){(void)g;(void)a;return 255;}
static void ram_write(struct gb_s *g,uint_fast32_t a,uint8_t v){(void)g;(void)a;(void)v;}
static void fail(struct gb_s *g,enum gb_error_e error,uint16_t addr){(void)error;(void)addr;retro_core *c=g->direct.priv;longjmp(c->boundary,1);}
static void line(struct gb_s *g,const uint8_t *pixels,uint_fast8_t y){retro_core *c=g->direct.priv;if(y<144)for(unsigned x=0;x<160;x++)c->pixels[y*160+x]=pixels[x]&3;}
retro_result retro_validate(const uint8_t *h,size_t n,size_t bytes){
 if(!h||n<0x150||bytes!=32768)return RETRO_INVALID;
 if((h[0x143]&0x80)||h[0x147]!=0||h[0x148]!=0||h[0x149]!=0)return RETRO_UNSUPPORTED;
 uint8_t sum=0;for(unsigned i=0x134;i<=0x14c;i++)sum=(uint8_t)(sum-h[i]-1);
 return sum==h[0x14d]?RETRO_OK:RETRO_INVALID;
}
size_t retro_core_bytes(void){return sizeof(retro_core);}
retro_result retro_core_open(retro_core **out,void *mem,size_t n,const uint8_t *rom,size_t bytes){
 if(!out)return RETRO_INVALID;
 *out=NULL;
 retro_result r=retro_validate(rom,bytes,bytes);if(r!=RETRO_OK)return r;
 if(!mem||n<sizeof(retro_core)||executing)return RETRO_MEMORY;
 retro_core *c=mem;memset(c,0,sizeof(*c));c->rom=rom;executing=c;
 if(setjmp(c->boundary)){executing=NULL;return RETRO_ENGINE;}
 minigb_apu_audio_init(&c->apu);
 int rc=gb_init(&c->gb,rom_read,ram_read,ram_write,fail,c);
 if(rc){executing=NULL;return RETRO_ENGINE;}
 gb_init_lcd(&c->gb,line);c->open=true;executing=NULL;*out=c;return RETRO_OK;
}
retro_result retro_core_frame(retro_core *c,unsigned keys,bool (*cooperate)(void *),void *ctx){
 if(!c||!c->open||executing)return RETRO_INVALID;
 if(cooperate&&!cooperate(ctx))return RETRO_CANCELLED;
 executing=c;if(setjmp(c->boundary)){executing=NULL;return RETRO_ENGINE;}
 c->gb.direct.joypad=(uint8_t)~keys;c->gb.gb_frame=false;
 /* Hard instruction bound also contains malformed/hung programs. Cooperative
  * cancellation every256 instructions; caller can yield watchdog/RTOS here. */
 unsigned i;for(i=0;i<200000&&!c->gb.gb_frame;i++){
  if((i&255)==0&&cooperate&&!cooperate(ctx)){executing=NULL;return RETRO_CANCELLED;}
  __gb_step_cpu(&c->gb);
 }
 if(!c->gb.gb_frame){executing=NULL;return RETRO_ENGINE;}
 minigb_apu_audio_callback(&c->apu,c->stereo);
 for(unsigned j=0;j<AUDIO_SAMPLES;j++)c->mono[j]=(int16_t)(((int32_t)c->stereo[2*j]+c->stereo[2*j+1])/2);
 executing=NULL;return RETRO_OK;
}
const uint8_t *retro_core_pixels(const retro_core *c){return c&&c->open?c->pixels:NULL;}
size_t retro_core_pcm(const retro_core *c,const int16_t **p){if(!c||!c->open||!p)return 0;*p=c->mono;return AUDIO_SAMPLES;}
uint8_t retro_core_peek(retro_core *c,uint16_t a){if(!c||!c->open||executing)return 255;executing=c;if(setjmp(c->boundary)){executing=NULL;return 255;}uint8_t v=__gb_read(&c->gb,a);executing=NULL;return v;}
void retro_core_close(retro_core *c){if(c&&!executing){c->open=false;c->rom=NULL;memset(c->mono,0,sizeof(c->mono));}}
