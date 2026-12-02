/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#include "retro_session.h"
#include <string.h>
/* No heap classes or HAL are guessed here: one caller supplies owned, capped
 * allocation/I/O/audio boundaries. UI must copy a published frame, not retain
 * pointers across tick/stop. No core access from foreign tasks. */
void retro_session_init(retro_session *s,const retro_session_io *io){memset(s,0,sizeof(*s));if(io)s->io=*io;}
static bool cooperate(void *p){retro_session *s=p;return !__atomic_load_n(&s->stop_requested,__ATOMIC_ACQUIRE)&&(!s->io.cooperate||s->io.cooperate(s->io.ctx));}
static void reclaim(retro_session *s){
 if(s->core)retro_core_close(s->core);
 s->core=NULL;
 if(s->state)s->io.release(s->io.ctx,s->state);
 if(s->rom)s->io.release(s->io.ctx,s->rom);
 s->state=NULL;s->rom=NULL;s->phase=RETRO_EMPTY;
}
retro_result retro_session_load(retro_session *s,size_t bytes){
 if(!s||s->phase!=RETRO_EMPTY||!s->io.allocate||!s->io.release||!s->io.read||!s->io.close||!s->io.drain)return RETRO_INVALID;
 s->phase=RETRO_LOADING;__atomic_store_n(&s->stop_requested,false,__ATOMIC_RELEASE);
 uint8_t header[0x150];retro_result result=RETRO_INVALID;
 if(bytes!=32768)goto closed;
 if(!cooperate(s)){result=RETRO_CANCELLED;goto closed;}
 if(!s->io.read(s->io.ctx,header,sizeof(header)))goto closed;
 result=retro_validate(header,sizeof(header),bytes);if(result!=RETRO_OK)goto closed;
 s->rom=s->io.allocate(s->io.ctx,bytes);
 s->state=s->rom?s->io.allocate(s->io.ctx,retro_core_bytes()):NULL;
 if(!s->rom||!s->state){result=RETRO_MEMORY;goto closed;}
 memcpy(s->rom,header,sizeof(header));
 for(size_t off=sizeof(header);off<bytes;){
  if(!cooperate(s)){result=RETRO_CANCELLED;goto closed;}
  size_t n=bytes-off;if(n>4096)n=4096;
  if(!s->io.read(s->io.ctx,s->rom+off,n)){result=RETRO_INVALID;goto closed;}off+=n;
 }
closed:
 if(!s->io.close(s->io.ctx))result=RETRO_INVALID;
 if(result==RETRO_OK)result=retro_core_open(&s->core,s->state,retro_core_bytes(),s->rom,bytes);
 if(result==RETRO_OK)s->phase=RETRO_RUNNING;else reclaim(s);
 return result;
}
retro_result retro_session_tick(retro_session *s,unsigned keys){
 if(!s)return RETRO_INVALID;
 if(s->phase==RETRO_PAUSED)return cooperate(s)?RETRO_OK:RETRO_CANCELLED;
 if(s->phase!=RETRO_RUNNING)return RETRO_INVALID;
 retro_result r=retro_core_frame(s->core,keys,cooperate,s);
 if(r!=RETRO_OK)return r;
 const int16_t *pcm=NULL;size_t n=retro_core_pcm(s->core,&pcm);
 if(s->io.audio&&!s->io.audio(s->io.ctx,pcm,n))return RETRO_ENGINE;
 return RETRO_OK;
}
void retro_session_pause(retro_session *s,bool paused){if(s&&(s->phase==RETRO_RUNNING||s->phase==RETRO_PAUSED))s->phase=paused?RETRO_PAUSED:RETRO_RUNNING;}
void retro_session_request_stop(retro_session *s){if(s)__atomic_store_n(&s->stop_requested,true,__ATOMIC_RELEASE);}
retro_result retro_session_stop(retro_session *s){
 if(!s)return RETRO_INVALID;
 if(s->phase==RETRO_EMPTY)return RETRO_OK;
 if(s->phase==RETRO_LOADING)return RETRO_INVALID; /* owner must return from load */
 s->phase=RETRO_STOPPING;retro_session_request_stop(s);
 if(!s->io.drain(s->io.ctx)){s->phase=RETRO_RETAINED;return RETRO_MEMORY;}
 reclaim(s);return RETRO_OK;
}
