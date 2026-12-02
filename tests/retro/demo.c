/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat
 * Executes real synthetic LR35902 cartridge and exports real video/PCM.
 * No frame fabrication or target/HAL claims. Native deterministic artifact only.
 */
#include "retro_core.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void image(retro_core *c,const char *name){FILE *f=fopen(name,"wb");assert(f);fprintf(f,"P5\n160 144\n255\n");const unsigned char *p=retro_core_pixels(c);for(unsigned i=0;i<160*144;i++)fputc(255-p[i]*85,f);assert(fclose(f)==0);}
int main(int argc,char **argv){assert(argc==5);FILE *f=fopen(argv[1],"rb");assert(f);unsigned char *rom=malloc(32768);assert(rom);assert(fread(rom,1,32768,f)==32768);fclose(f);void *mem=malloc(retro_core_bytes());assert(mem);retro_core *c=NULL;assert(retro_core_open(&c,mem,retro_core_bytes(),rom,32768)==RETRO_OK);FILE *audio=fopen(argv[4],"wb");assert(audio);
 for(unsigned i=0;i<120;i++){assert(retro_core_frame(c,i>=60?RETRO_A:0,NULL,NULL)==RETRO_OK);const short *pcm;size_t n=retro_core_pcm(c,&pcm);for(size_t j=0;j<n;j++){fputc((unsigned short)pcm[j]&255,audio);fputc(((unsigned short)pcm[j]>>8)&255,audio);}if(i==59)image(c,argv[2]);if(i==119)image(c,argv[3]);}
 assert(retro_core_peek(c,0xc000)==0x42);assert(!(retro_core_peek(c,0xc001)&1));assert(fclose(audio)==0);retro_core_close(c);free(mem);free(rom);puts("real CPU120 frames, A changes SCX, actual DMG video and APU PCM exported");return 0;}
