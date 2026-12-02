#!/usr/bin/env python3
"""Extract exact production main NVS boot/launch transaction; SDK double only."""
from pathlib import Path
import os,subprocess
R=Path(__file__).resolve().parents[1];O=Path(os.environ['CYM_TEST_OUT'])/'retro-boot-host'
def function(text,sig):
 a=text.index(sig);b=text.index('{',a);i=b+1;depth=1
 while depth:
  depth+=(text[i]=='{')-(text[i]=='}');i+=1
 return text[a:i]
P=r"""
#include "game_mode.h"
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
typedef int nvs_handle_t;typedef int esp_err_t;
#define ESP_OK 0
#define ESP_ERR_NVS_NOT_FOUND 1
#define NVS_READWRITE 2
#define ESP_RST_SW 3
#define ESP_LOGW(...) ((void)0)
#define ESP_LOGI(...) ((void)0)
#define pdTRUE 1
static game_selection s_retro_boot_selection,selection;
static game_intent intent;
static bool has_intent,has_selection,s_game_reboot_frozen,held,busy,frozen;
static int open_fail,set_fail,erase_fail,commit_fail,read_fail,reset_reason=ESP_RST_SW,mutex_fail,restarts,erases,commits;
static void *sd_spi_mutex=(void*)1;
static void init_boot_button(void){}
static bool game_boot_button_pressed(void){return held;}
static int esp_reset_reason(void){return reset_reason;}
static int nvs_open(const char*n,int mode,int*h){assert(!strcmp(n,"cym_game")&&mode==NVS_READWRITE);*h=7;return open_fail;}
static void nvs_close(int h){assert(h==7);}
static int nvs_get_blob(int h,const char*k,void*out,size_t*n){assert(h==7);if(read_fail)return 2;if(!strcmp(k,"intent")){if(!has_intent)return ESP_ERR_NVS_NOT_FOUND;assert(*n==sizeof(intent));memcpy(out,&intent,sizeof(intent));}else{assert(!strcmp(k,"selection"));if(!has_selection)return ESP_ERR_NVS_NOT_FOUND;assert(*n==sizeof(selection));memcpy(out,&selection,sizeof(selection));}return 0;}
static int nvs_set_blob(int h,const char*k,const void*in,size_t n){assert(h==7);if(set_fail)return 2;if(!strcmp(k,"intent")){assert(n==sizeof(intent));memcpy(&intent,in,n);has_intent=true;}else{assert(!strcmp(k,"selection")&&n==sizeof(selection));memcpy(&selection,in,n);has_selection=true;}return 0;}
static int nvs_erase_key(int h,const char*k){assert(h==7);erases++;if(erase_fail)return 2;if(!strcmp(k,"intent"))has_intent=false;else{assert(!strcmp(k,"selection"));has_selection=false;}return 0;}
static int nvs_commit(int h){assert(h==7);commits++;return commit_fail;}
static const char *game_storage_blocker(void){return busy?"Chat pending":NULL;}
static bool storage_gate_freeze(void){if(frozen)return false;frozen=true;return true;}
static void storage_gate_thaw(void){frozen=false;}
static int xSemaphoreTake(void*h,int t){assert(h==sd_spi_mutex&&t==0);return !mutex_fail;}
static void xSemaphoreGive(void*h){assert(h==sd_spi_mutex);}
static void esp_restart(void){restarts++;}
"""
C=r"""
static void reset(void){has_intent=has_selection=s_game_reboot_frozen=held=busy=frozen=false;open_fail=set_fail=erase_fail=commit_fail=read_fail=mutex_fail=restarts=erases=commits=0;reset_reason=ESP_RST_SW;memset(&intent,0,sizeof(intent));memset(&selection,0,sizeof(selection));}
int main(void){
 reset();busy=true;assert(strstr(retro_record_reboot("legal.gb"),"Chat"));assert(!has_intent&&!has_selection&&!restarts&&!s_game_reboot_frozen);
 reset();assert(retro_record_reboot("../bad.gb"));assert(!commits&&!restarts);
 for(int f=0;f<5;f++){reset();if(f==0)open_fail=2;if(f==1)set_fail=2;if(f==2)commit_fail=2;if(f==3)mutex_fail=1;if(f==4)frozen=true;assert(retro_record_reboot("legal.gb"));assert(!restarts&&!s_game_reboot_frozen);}
 reset();retro_record_reboot("legal.gb");assert(restarts==1&&has_intent&&has_selection&&frozen);assert(game_early_consume(ESP_OK)==GAME_RETRO);assert(!has_intent&&!has_selection);assert(!strcmp(s_retro_boot_selection.name,"legal.gb"));assert(game_early_consume(ESP_OK)==GAME_NORMAL);
 for(int f=0;f<8;f++){reset();retro_record_reboot("legal.gb");if(f==0)held=true;if(f==1)reset_reason=0;if(f==2)selection.name[0]^=1;if(f==3)has_selection=false;if(f==4)commit_fail=2;if(f==5)erase_fail=2;if(f==6)read_fail=2;if(f==7)open_fail=2;assert(game_early_consume(ESP_OK)==GAME_NORMAL);}
 reset();retro_record_reboot("legal.gb");int prior=erases;assert(game_early_consume(2)==GAME_NORMAL);assert(erases==prior);
 reset();game_mode_io io=game_nvs_io(7);assert(game_mode_record(&io,GAME_DOOM));assert(game_early_consume(ESP_OK)==GAME_DOOM);assert(!has_intent);
 puts("Production NVS selection+intent atomic staging/consume/old mode/reset/BOOT/busy/open/set/erase/commit faults PASS");return 0;}
"""
def main():
 O.mkdir(parents=True,exist_ok=True);text=(R/'ESP32C5/main/main.c').read_text()
 signatures=['static game_read game_nvs_read(','static bool game_nvs_set(','static bool game_nvs_erase(','static bool game_nvs_commit(','static game_mode_io game_nvs_io(','static game_mode game_early_consume(','static const char *retro_record_reboot(const char *name)']
 (O/'cases.c').write_text(P+'\n'+'\n'.join(function(text,s) for s in signatures)+'\n'+C)
 cmd=['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(R/'ESP32C5/components/cym_doom/include'),str(O/'cases.c'),str(R/'ESP32C5/components/cym_doom/game_mode.c'),'-o',str(O/'cases')]
 p=subprocess.run(cmd,capture_output=True,text=True);(O/'compile.log').write_text(p.stdout+p.stderr)
 if p.returncode:raise RuntimeError(p.stdout+p.stderr)
 p=subprocess.run([str(O/'cases')],capture_output=True,text=True);(O/'runtime.log').write_text(p.stdout+p.stderr);print(p.stdout+p.stderr)
 if p.returncode:raise RuntimeError(str(p.returncode))
if __name__=='__main__':main()
