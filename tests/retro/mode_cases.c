#include "game_mode.h"
#include <assert.h>
#include <string.h>
static game_intent v;static int present,rf,sf,ef,cf;
static game_read rd(void*c,game_intent*out){(void)c;*out=v;return rf?GAME_READ_FAULT:present?GAME_FOUND:GAME_ABSENT;}
static bool wr(void*c,const game_intent*in){(void)c;if(sf)return false;v=*in;present=1;return true;}
static bool er(void*c){(void)c;if(ef)return false;present=0;return true;}
static bool co(void*c){(void)c;return !cf;}
int main(void){game_mode_io io={0,rd,wr,er,co};game_selection s;
 assert(GAME_RETRO==3);assert(game_selection_make(&s,"legal.gb"));assert(game_selection_valid(&s));
 for(unsigned i=0;i<sizeof(s);i++){game_selection x=s;((unsigned char*)&x)[i]^=1;assert(!game_selection_valid(&x));}
 assert(!game_selection_make(&s,"../bad.gb"));assert(!game_selection_make(&s,"/bad.gb"));assert(!game_selection_make(&s,"bad\\x.gb"));assert(!game_selection_make(&s,"bad.zip"));
 char longname[100];memset(longname,'a',99);longname[99]=0;assert(!game_selection_make(&s,longname));
 for(int supported=0;supported<2;supported++)for(int sw=0;sw<2;sw++)for(int boot=0;boot<2;boot++){
 assert(game_mode_record(&io,GAME_RETRO));assert(game_mode_consume(&io,supported,sw,boot)==((supported&&sw&&!boot)?GAME_RETRO:GAME_NORMAL));assert(!present);
 }
 assert(!game_mode_record(&io,GAME_ARDUBOY));
 v=(game_intent){0x43594d47,0x00010003,0};v.check=v.magic^v.version_mode^0xa5a55a5a;present=1;assert(game_mode_consume(&io,1,1,0)==GAME_NORMAL);
 for(int f=0;f<4;f++){assert(game_mode_record(&io,GAME_RETRO));rf=f==0;ef=f==1;cf=f==2;assert(game_mode_consume(&io,1,1,f==3)==GAME_NORMAL);rf=ef=cf=0;present=0;}
 sf=1;assert(!game_mode_record(&io,GAME_RETRO));sf=0;cf=1;assert(!game_mode_record(&io,GAME_RETRO));return 0;}
