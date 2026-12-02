/* CYM game integration; GPL-2.0-or-later. See LICENSE.engine and NOTICE.md. */
/* One bounded, versioned intent. No NVS repair, partition selection or OTA. */
#include "game_mode.h"
#include <string.h>
#define INTENT_MAGIC UINT32_C(0x43594d47)
#define INTENT_V1_DOOM UINT32_C(0x00010001)
#define INTENT_V2_RETRO UINT32_C(0x00020003)
#define INTENT_SALT UINT32_C(0xa5a55a5a)
_Static_assert(sizeof(game_selection)==104, "selection is bounded to 104 bytes");
_Static_assert(sizeof(game_intent)==12, "intent is bounded to 12 bytes");
bool game_mode_record(const game_mode_io *io,game_mode mode)
{
 if (!io || !io->set || !io->erase || !io->commit || (mode!=GAME_DOOM && mode!=GAME_RETRO)) return false;
 uint32_t wire=mode==GAME_DOOM?INTENT_V1_DOOM:INTENT_V2_RETRO;
 game_intent v={INTENT_MAGIC,wire,INTENT_MAGIC^wire^INTENT_SALT};
 if (!io->set(io->ctx,&v)) return false;
 if (io->commit(io->ctx)) return true;
 /* Never reboot after a failed commit. Best-effort invalidate the pending key. */
 if (io->erase(io->ctx)) (void)io->commit(io->ctx);
 return false;
}
game_mode game_mode_consume(const game_mode_io *io,bool supported,bool software_reset,bool boot_held)
{
 if (!io || !io->read || !io->erase || !io->commit) return GAME_NORMAL;
 game_intent v={0};game_read r=io->read(io->ctx,&v);
 if (r==GAME_ABSENT) return GAME_NORMAL;
 /* Consume corrupt, wrongly typed, stale and unreadable keys too. Fail closed. */
 if (!io->erase(io->ctx) || !io->commit(io->ctx)) return GAME_NORMAL;
 if (r!=GAME_FOUND || !supported || !software_reset || boot_held) return GAME_NORMAL;
 if (v.magic!=INTENT_MAGIC || (v.version_mode!=INTENT_V1_DOOM && v.version_mode!=INTENT_V2_RETRO) ||
     v.check!=(v.magic^v.version_mode^INTENT_SALT)) return GAME_NORMAL;
 return v.version_mode==INTENT_V1_DOOM?GAME_DOOM:GAME_RETRO;
}

static bool selection_name(const char *name){
 if(!name)return false;
 size_t n=0;while(n<GAME_SELECTION_NAME_BYTES && name[n])n++;
 if(n<4||n>=GAME_SELECTION_NAME_BYTES||name[0]=='.')return false;
 for(size_t i=0;i<n;i++)if((unsigned char)name[i]<32||name[i]=='/'||name[i]=='\\')return false;
 return name[n-3]=='.'&&(name[n-2]=='g'||name[n-2]=='G')&&(name[n-1]=='b'||name[n-1]=='B');
}
static uint32_t selection_check(const game_selection *s){
 uint32_t h=2166136261u;
 const unsigned char *p=(const void *)s;
 for(size_t i=0;i<offsetof(game_selection,check);i++)h=(h^p[i])*16777619u;
 return h;
}
bool game_selection_make(game_selection *s,const char *name){
 if(!s||!selection_name(name))return false;
 memset(s,0,sizeof(*s));s->version=0x00020003;memcpy(s->name,name,strlen(name));s->check=selection_check(s);return true;
}
bool game_selection_valid(const game_selection *s){
 if(!s||s->version!=0x00020003||s->check!=selection_check(s)||!selection_name(s->name))return false;
 size_t n=strlen(s->name);for(size_t i=n;i<sizeof(s->name);i++)if(s->name[i])return false;
 return true;
}
