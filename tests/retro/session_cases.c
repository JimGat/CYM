/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#include "retro_session.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned allocs,frees,reads,closes,nonzero;static int fail_after=-1,fail_read=-1,fail_close,drain_busy,cancel;static unsigned char source[32768];static size_t pos;
static void *allocate(void *p,size_t n){(void)p;if(fail_after==0)return NULL;if(fail_after>0)fail_after--;void *m=malloc(n);if(m)allocs++;return m;}
static void release(void *p,void *m){(void)p;if(m){frees++;free(m);}}
static bool read_bytes(void *p,void *b,size_t n){(void)p;if(fail_read==0)return false;if(fail_read>0)fail_read--;assert(n<=4096&&pos+n<=sizeof(source));memcpy(b,source+pos,n);pos+=n;reads++;return true;}
static bool close_file(void *p){(void)p;closes++;return !fail_close;}
static bool cooperate(void *p){(void)p;return !cancel;}
static bool audio(void *p,const int16_t *pcm,size_t n){(void)p;for(size_t i=0;i<n;i++)nonzero+=pcm[i]!=0;return true;}
static bool drain(void *p){(void)p;return !drain_busy;}
static retro_session_io io={NULL,allocate,release,read_bytes,close_file,cooperate,audio,drain};
static void reset(void){assert(allocs==frees);pos=0;fail_after=fail_read=-1;fail_close=drain_busy=cancel=0;}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(source,1,sizeof(source),f)==sizeof(source));fclose(f);retro_session s;
 reset();retro_session_init(&s,&io);assert(retro_session_load(&s,sizeof(source))==RETRO_OK);assert(s.phase==RETRO_RUNNING);assert(reads>=8&&closes==1);
 for(int i=0;i<4;i++)assert(retro_session_tick(&s,RETRO_A)==RETRO_OK);assert(nonzero>0);unsigned char before=retro_core_peek(s.core,0xc001);assert(!(before&1));
 retro_session_pause(&s,true);assert(s.phase==RETRO_PAUSED);assert(retro_session_tick(&s,0)==RETRO_OK);assert(retro_core_peek(s.core,0xc001)==before);retro_session_pause(&s,false);assert(s.phase==RETRO_RUNNING);
 for(int i=0;i<4;i++)assert(retro_session_tick(&s,0)==RETRO_OK);assert(retro_core_peek(s.core,0xc001)&1);
 drain_busy=1;unsigned saved=frees;assert(retro_session_stop(&s)==RETRO_MEMORY);assert(s.phase==RETRO_RETAINED&&s.core&&frees==saved);drain_busy=0;assert(retro_session_stop(&s)==RETRO_OK);assert(s.phase==RETRO_EMPTY&&allocs==frees);
 for(int j=0;j<3;j++){reset();retro_session_init(&s,&io);assert(retro_session_load(&s,sizeof(source))==RETRO_OK);assert(retro_session_tick(&s,0)==RETRO_OK);assert(retro_session_stop(&s)==RETRO_OK);}
 for(int j=0;j<2;j++){reset();fail_after=j;retro_session_init(&s,&io);assert(retro_session_load(&s,sizeof(source))==RETRO_MEMORY);assert(allocs==frees);}
 for(int j=0;j<9;j++){reset();fail_read=j;retro_session_init(&s,&io);assert(retro_session_load(&s,sizeof(source))!=RETRO_OK);assert(allocs==frees);}
 reset();cancel=1;retro_session_init(&s,&io);assert(retro_session_load(&s,sizeof(source))==RETRO_CANCELLED);assert(allocs==frees);
 reset();fail_close=1;retro_session_init(&s,&io);assert(retro_session_load(&s,sizeof(source))!=RETRO_OK);assert(allocs==frees);
 reset();retro_session_init(&s,&io);assert(retro_session_load(&s,32767)!=RETRO_OK);assert(allocs==frees);
 puts("session: real PCM/input/pause/reopen, allocation/read/close/cancel faults, drain-retains-until-quiescent PASS");return 0;}
