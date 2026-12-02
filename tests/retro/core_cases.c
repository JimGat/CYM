/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#include "retro_core.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int cancel_now, polls;
static bool cooperate(void *p){(void)p;polls++;return !cancel_now;}
static unsigned hash(const unsigned char *p,size_t n){unsigned h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
int main(int argc,char **argv){
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);unsigned char *rom=malloc(32768);assert(fread(rom,1,32768,f)==32768);fclose(f);
 assert(retro_validate(rom,0x150,32768)==RETRO_OK);
 for(size_t n=0;n<0x150;n++)assert(retro_validate(rom,n,32768)!=RETRO_OK);
 assert(retro_validate(rom,0x150,32767)!=RETRO_OK);assert(retro_validate(rom,0x150,32769)!=RETRO_OK);
 unsigned offsets[]={0x143,0x147,0x148,0x149,0x14d};
 for(unsigned i=0;i<5;i++){unsigned char old=rom[offsets[i]];rom[offsets[i]]=255;assert(retro_validate(rom,0x150,32768)!=RETRO_OK);rom[offsets[i]]=old;}
 void *mem=calloc(1,retro_core_bytes());assert(mem);retro_core *c=NULL;
 assert(retro_core_open(&c,mem,retro_core_bytes()-1,rom,32768)!=RETRO_OK);
 assert(retro_core_open(&c,mem,retro_core_bytes(),rom,32768)==RETRO_OK);
 for(int i=0;i<4;i++)assert(retro_core_frame(c,0,cooperate,NULL)==RETRO_OK);
 assert(retro_core_peek(c,0xc000)==0x42);assert(retro_core_peek(c,0xc001)&1);
 const unsigned char *pixels=retro_core_pixels(c);assert(pixels);
 for(int y=0;y<144;y++)for(int x=0;x<160;x++)assert(pixels[y*160+x]==(unsigned)((x&1)?0:1));
 unsigned normal=hash(pixels,160*144);assert(normal==0xcff041c5u);
 const short *pcm;size_t n=retro_core_pcm(c,&pcm);assert(n>0&&n<=512);size_t nonzero=0;for(size_t i=0;i<n;i++)nonzero+=pcm[i]!=0;assert(nonzero>0);
 for(int i=0;i<4;i++)assert(retro_core_frame(c,RETRO_A,cooperate,NULL)==RETRO_OK);
 assert(!(retro_core_peek(c,0xc001)&1));assert(hash(retro_core_pixels(c),160*144)!=normal);assert(hash(retro_core_pixels(c),160*144)==0x595d99c5u);
 for(int y=0;y<144;y++)for(int x=0;x<160;x++)assert(pixels[y*160+x]==(unsigned)((x&1)?1:0));
 unsigned pressed=hash(pixels,160*144);cancel_now=1;assert(retro_core_frame(c,RETRO_A,cooperate,NULL)==RETRO_CANCELLED);assert(polls>0);retro_core_close(c);
 cancel_now=0;assert(retro_core_open(&c,mem,retro_core_bytes(),rom,32768)==RETRO_OK);assert(retro_core_frame(c,0,cooperate,NULL)==RETRO_OK);retro_core_close(c);
 printf("CPU42 frame_hash=%08x input_hash=%08x PCM=%zu nonzero=%zu state_bytes=%zu polls=%d PASS\n",normal,pressed,n,nonzero,retro_core_bytes(),polls);
 /* Invalid instruction reaches bounded adapter failure, never aborts host. */
 rom[0x150]=0xd3;assert(retro_core_open(&c,mem,retro_core_bytes(),rom,32768)==RETRO_OK);
 assert(retro_core_frame(c,0,cooperate,NULL)==RETRO_ENGINE);retro_core_close(c);
 free(mem);free(rom);return 0;
}
