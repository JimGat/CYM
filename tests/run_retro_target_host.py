#!/usr/bin/env python3
"""Actual Retro target worker/session/core + actual LVGL; SDK/RTOS/codec mocked.
No hardware, RF or fake core. Outputs must be isolated with CYM_TEST_OUT.
"""
from pathlib import Path
import os,subprocess,json,sys
R=Path(__file__).resolve().parents[1]
O=Path(os.environ['CYM_TEST_OUT'])/'retro-target-host'
S={
'esp_heap_caps.h':r"""#pragma once
#include <stddef.h>
#define MALLOC_CAP_SPIRAM 1
#define MALLOC_CAP_8BIT 2
#define MALLOC_CAP_INTERNAL 4
void *heap_caps_malloc(size_t,int);void heap_caps_free(void*);
size_t heap_caps_get_free_size(int);size_t heap_caps_get_largest_free_block(int);
""",
'esp_timer.h':r"""#pragma once
#include <stdint.h>
int64_t esp_timer_get_time(void);
""",
'esp_log.h':r"""#define ESP_LOGI(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define ESP_LOGE(...) ((void)0)
""",
'freertos/FreeRTOS.h':r"""#pragma once
#include <stdbool.h>
#include <stdint.h>
#define pdTRUE 1
#define pdPASS 1
#define pdMS_TO_TICKS(x) ((x)/10)
typedef unsigned TickType_t;
""",
'freertos/task.h':r"""#pragma once
typedef void *TaskHandle_t;
enum {eRunning,eSuspended};
int eTaskGetState(TaskHandle_t);void vTaskDelete(TaskHandle_t);void vTaskDelay(int);void vTaskSuspend(void*);
int xTaskCreate(void(*)(void*),const char*,int,void*,int,TaskHandle_t*);
""",
'freertos/semphr.h':r"""#pragma once
typedef void *SemaphoreHandle_t;
int xSemaphoreTake(SemaphoreHandle_t,int);void xSemaphoreGive(SemaphoreHandle_t);
SemaphoreHandle_t xSemaphoreCreateMutex(void);void vSemaphoreDelete(SemaphoreHandle_t);
"""}
H=r"""
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "retro_target.c"
static int task_state=eRunning,task_deleted,back_calls,home_calls,launch_calls;
static void (*scheduled)(void*);static jmp_buf suspended;
static size_t allocations,ps_free=8*1024*1024,internal_free=256*1024;static int fail_allocate,fail_task;
static unsigned audio_writes,audio_nonzero,audio_starts,audio_stops,fail_stops,paused_seen,retain_seen,stop_at;
static unsigned cpu42,input_seen;static int scenario;
static int64_t clock_us;
static lv_color_t fb[480*320];static int width,height;
SemaphoreHandle_t sd_spi_mutex=(void*)1;
void *heap_caps_malloc(size_t n,int caps){assert(caps==(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));if(fail_allocate)return NULL;void*p=malloc(n);if(p)allocations++;return p;}
void heap_caps_free(void*p){if(p){assert(allocations);allocations--;free(p);}}
size_t heap_caps_get_free_size(int caps){return caps==PS_CAPS?ps_free:internal_free;}
size_t heap_caps_get_largest_free_block(int caps){return heap_caps_get_free_size(caps);}
int64_t esp_timer_get_time(void){clock_us+=100;return clock_us;}
int xSemaphoreTake(SemaphoreHandle_t h,int t){(void)t;return h!=NULL;}
void xSemaphoreGive(SemaphoreHandle_t h){assert(h);}
SemaphoreHandle_t xSemaphoreCreateMutex(void){return malloc(1);}
void vSemaphoreDelete(SemaphoreHandle_t h){free(h);}
int xTaskCreate(void(*fn)(void*),const char*n,int stack,void*arg,int pri,TaskHandle_t*out){(void)n;(void)arg;assert(stack==4096&&pri==2);if(fail_task)return 0;scheduled=fn;*out=(void*)2;task_state=eRunning;return pdPASS;}
int eTaskGetState(TaskHandle_t h){assert(h);return task_state;}
void vTaskDelete(TaskHandle_t h){assert(h&&task_state==eSuspended);task_deleted++;}
void vTaskSuspend(void*h){assert(!h);task_state=eSuspended;longjmp(suspended,1);}
void vTaskDelay(int ticks){
 assert(ticks>0);clock_us+=(int64_t)ticks*10000;
 if(LOAD(retained)){retain_seen++;assert(session.rom||session.phase==RETRO_EMPTY);}
 if(scenario==1&&LOAD(paused)){paused_seen++;if(paused_seen>=2)STORE(paused,false);}
}
bool doom_audio_begin(void){audio_starts++;return true;}
bool doom_audio_healthy(void){return true;}
bool doom_audio_write(const int16_t*p,size_t n){
 assert(n==256);audio_writes++;for(size_t i=0;i<n;i++)audio_nonzero+=p[i]!=0;
 if(retro_core_peek(session.core,0xc000)==0x42)cpu42++;
 if(audio_writes>=4&&scenario==1&&!paused_seen)STORE(paused,true);
 if(audio_writes>=6){STORE(keys,RETRO_A);if(!(retro_core_peek(session.core,0xc001)&1))input_seen++;}
 if(stop_at&&audio_writes>=stop_at)STORE(cancel,true);
 return true;
}
int doom_audio_end(void){audio_stops++;if(fail_stops){fail_stops--;return -1;}return 0;}
static void run_worker(void){assert(scheduled&&job);if(!setjmp(suspended))scheduled(NULL);assert(LOAD(done));}
static void back(void){back_calls++;}
static void home(void){home_calls++;}
static char expected_name[96];
static const char *launch(const char *name){assert(!strcmp(name,expected_name));launch_calls++;return "NVS refusal injected";}
static void flush(lv_disp_drv_t*d,const lv_area_t*a,lv_color_t*p){
 for(int y=a->y1;y<=a->y2;y++)for(int x=a->x1;x<=a->x2;x++)fb[y*width+x]=*p++;
 lv_disp_flush_ready(d);
}
static void capture(const char*path){lv_refr_now(NULL);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",width,height);for(int i=0;i<width*height;i++){lv_color32_t c;c.full=lv_color_to32(fb[i]);unsigned char rgb[]={c.ch.red,c.ch.green,c.ch.blue};fwrite(rgb,1,3,f);}fclose(f);}
static void coords(unsigned i,int*x,int*y){*x=layout.button[i].x+2;*y=layout.button[i].y+2;}
static void press(unsigned i){int x,y;coords(i,&x,&y);assert(retro_target_touch_snapshot(&x,&y,1));}
static void exit_and_join(void){request_exit();if(job)run_worker();update(NULL);assert(!job&&!overlay&&!allocations);}
int main(int argc,char**argv){
 assert(argc==4);width=atoi(argv[1]);height=atoi(argv[2]);lv_init();static lv_color_t draw[480*20];static lv_disp_draw_buf_t db;lv_disp_draw_buf_init(&db,draw,NULL,width*20);static lv_disp_drv_t d;lv_disp_drv_init(&d);d.hor_res=width;d.ver_res=height;d.draw_buf=&db;d.flush_cb=flush;lv_disp_drv_register(&d);
 retro_target_configure(launch,back);
 retro_target_browser();assert(job&&status);assert(strstr(lv_label_get_text(status),"Reading"));run_worker();update(NULL);assert(!job&&page.count==8&&page.more);
 memcpy(expected_name,page.names[0],sizeof(expected_name));lv_obj_t *list=lv_obj_get_child(overlay,1);assert(lv_obj_get_child_cnt(list)==8);lv_event_send(lv_obj_get_child(list,0),LV_EVENT_CLICKED,NULL);assert(job&&kind==JOB_VALIDATE);run_worker();update(NULL);assert(launch_calls==1&&strstr(lv_label_get_text(status),"NVS refusal"));
 request_exit();update(NULL);assert(back_calls==1&&!overlay&&!job);
 retro_target_browser();request_exit();run_worker();task_state=eRunning;update(NULL);assert(job&&overlay);task_state=eSuspended;update(NULL);assert(back_calls==2&&!job&&!overlay);
 /* Real core driven through actual target file/allocator/audio/frame adapter. */
 retro_target_boot("legal.gb",true,home);assert(job&&canvas);lv_obj_update_layout(overlay);
 for(unsigned i=0;i<10;i++){lv_obj_t*b=lv_obj_get_child(overlay,i+1);lv_area_t a;lv_obj_get_coords(b,&a);assert(a.x1>=0&&a.y1>=0&&a.x2<width&&a.y2<height);assert(!retro_rect_overlap(layout.view,(retro_rect){a.x1,a.y1,a.x2-a.x1+1,a.y2-a.y1+1}));}
 int x[2],y[2];coords(0,x,y);coords(4,x+1,y+1);assert(retro_target_touch_snapshot(x,y,2)&&LOAD(keys)==(RETRO_UP|RETRO_A));retro_target_touch_snapshot(x,y,0);assert(!LOAD(keys));
 press(8);assert(LOAD(paused));assert(!strcmp(lv_label_get_text(lv_obj_get_child(lv_obj_get_child(overlay,9),0)),"Resume"));press(8);assert(LOAD(paused));retro_target_touch_snapshot(x,y,0);press(8);assert(!LOAD(paused));retro_target_touch_snapshot(x,y,0);
 scenario=1;stop_at=15;run_worker();assert(cpu42&&input_seen&&audio_nonzero&&paused_seen&&audio_starts>=2&&audio_stops>=2);assert(ready_frame);assert(!session.core&&!session.rom);
 /* Retained copied mailbox is real core output, not a fake screenshot. */
 update(NULL); /* With suspended worker this shows end status, so test late join first next cycle. */
 request_exit();update(NULL);assert(!job&&!overlay&&!allocations);
 scenario=0;audio_writes=0;stop_at=12;fail_stops=3;retro_target_boot("legal.gb",true,home);assert(job);run_worker();assert(retain_seen);assert(ready_frame);
 task_state=eRunning;update(NULL);assert(job&&surface&&mailbox);lv_obj_update_layout(overlay);lv_refr_now(NULL);
 for(int yy=0;yy<layout.view.h;yy++)for(int xx=0;xx<layout.view.w;xx++)assert(fb[(yy+layout.view.y)*width+layout.view.x+xx].full==surface[yy*layout.view.w+xx]);
 capture(argv[3]);task_state=eSuspended;request_exit();update(NULL);assert(!job&&!allocations);
 /* Missing media, strict selection, memory/no fallback and task-start refusal. */
 retro_target_boot("../bad.gb",true,home);assert(!job&&status);request_exit();update(NULL);
 ps_free=1;retro_target_boot("legal.gb",true,home);assert(!job&&!allocations);request_exit();update(NULL);ps_free=8*1024*1024;
 fail_allocate=1;retro_target_boot("legal.gb",true,home);assert(!job&&!allocations);request_exit();update(NULL);fail_allocate=0;
 fail_task=1;retro_target_boot("legal.gb",true,home);assert(!job);request_exit();update(NULL);assert(!allocations);fail_task=0;
 /* Deleted screen cannot retain stale object pointers into asynchronous work. */
 retro_target_browser();lv_obj_del(overlay);assert(!overlay&&LOAD(cancel));run_worker();update(NULL);assert(!job&&!allocations);
 printf("Actual target adapter+core CPU42/input/PCM=%u, pause/resume/retained/drain/join/cancel/alloc, real LVGL %dx%d PASS\n",audio_nonzero,width,height);return 0;
}
"""
def main():
 O.mkdir(parents=True,exist_ok=True)
 for n,s in S.items():
  p=O/'stubs'/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(s)
 fixture=O/'sd';fixture.mkdir(exist_ok=True)
 # Original source-built MIT fixture. No proprietary data/logo/BIOS.
 import importlib.util
 spec=importlib.util.spec_from_file_location('cartridge',R/'tests/retro/make_cartridge.py');mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
 rom=mod.build() if hasattr(mod,'build') else mod.cartridge()
 for i in range(10):(fixture/('legal.gb' if i==0 else 'test%d.gb'%i)).write_bytes(rom)
 source=os.environ.get('CYM_RETRO_TARGET_SOURCE')
 (O/'host.c').write_text(H.replace('#include "retro_target.c"','#include "'+source+'"') if source else H)
 lv=R/'ESP32C5/managed_components/lvgl__lvgl';core=R/'ESP32C5/components/cym_retro'
 flags=['-std=gnu11','-O1','-g','-DLV_COLOR_16_SWAP=1','-DLV_CONF_SKIP=1','-DLV_MEM_CUSTOM=1','-DLV_MEM_CUSTOM_ALLOC=malloc','-DLV_MEM_CUSTOM_FREE=free','-DLV_MEM_CUSTOM_REALLOC=realloc','-DLV_MEM_CUSTOM_INCLUDE="stdlib.h"','-DLV_FONT_MONTSERRAT_12=1','-DMINIGB_APU_AUDIO_FORMAT_S16SYS','-DAUDIO_SAMPLE_RATE=22050','-DRETRO_SD_ROOT="'+str(fixture)+'"','-I'+str(O/'stubs'),'-I'+str(lv),'-I'+str(R/'ESP32C5/main'),'-I'+str(core/'include'),'-I'+str(core/'vendor'),'-I'+str(R/'ESP32C5/components/cym_doom/include')]
 p=subprocess.run(['cc',*flags,'-DESP_PLATFORM','-c',str(core/'retro_library.c'),'-o',str(O/'fat-library.o')],capture_output=True,text=True)
 (O/'fat-compile.log').write_text(p.stdout+p.stderr)
 if p.returncode:raise RuntimeError(p.stderr[-4000:])
 cmd=['cc',*flags,str(O/'host.c'),str(R/'ESP32C5/main/retro_target_layout.c'),str(R/'ESP32C5/components/cym_doom/game_mode.c'),*[str(core/n) for n in ['retro_core.c','retro_session.c','vendor/minigb_apu.c']],str(O/'fat-library.o'),*[str(p) for p in (lv/'src').rglob('*.c')],'-lm','-o',str(O/'host')]
 p=subprocess.run(cmd,capture_output=True,text=True);(O/'compile.log').write_text(p.stdout+p.stderr)
 if p.returncode:raise RuntimeError(p.stdout+p.stderr[-4000:])
 for w,h in [(320,240),(480,320)]:
  p=subprocess.run([str(O/'host'),str(w),str(h),str(O/('%dx%d.ppm'%(w,h)))],capture_output=True,text=True,timeout=30);(O/('%dx%d.log'%(w,h))).write_text(p.stdout+p.stderr);print(p.stdout+p.stderr)
  if p.returncode:raise RuntimeError('target host failed '+str(p.returncode))
if __name__=='__main__':main()
