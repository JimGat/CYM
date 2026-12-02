/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat
 * Main owns LVGL, one 4096-byte internal-stack worker owns SD/core/session.
 * The unchanged copied PCM sink is shared ONLY across mutually exclusive boots.
 * Sink/API calls confer no hardware qualification. */
#include "retro_target.h"
#include "retro_target_layout.h"
#include "retro_session.h"
#include "retro_library.h"
#include "game_mode.h"
#include "doom_audio.h"
#include "lvgl.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>
#include <stdio.h>
extern SemaphoreHandle_t sd_spi_mutex;
#define LOAD(v) __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define STORE(v,x) __atomic_store_n(&(v),(x),__ATOMIC_RELEASE)
#define PS_CAPS (MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)
#define PS_RESERVE (512u*1024u)
#define PS_LIMIT (384u*1024u)
#define INTERNAL_RESERVE (48u*1024u)
/* Bounded reservation for two internal stacks/TCBs and codec/I2S metadata.
 * SDK allocation failure remains checked; physical minima need qualification. */
#define INTERNAL_START_BUDGET (16u*1024u)
typedef enum {JOB_LIST,JOB_VALIDATE,JOB_RUN} job_kind;
static job_kind kind;
static TaskHandle_t job;
static bool cancel,done,paused,exiting,isolated,ready_frame,retained;
static unsigned keys,controls_held,offset;
static retro_result result;
static retro_library_page page;
static char selected[RETRO_NAME_BYTES];
static FILE *stream;
static retro_session session;
static size_t ps_owned;
static uint8_t *mailbox;
static uint16_t *surface;
static SemaphoreHandle_t frame_lock;
static retro_layout layout;
static lv_obj_t *overlay,*status,*canvas;
static lv_timer_t *timer;
static void (*return_back)(void),(*return_home)(void);
static const char *(*record_launch)(const char *);
static bool audio_on;
static int16_t pcm_block[DOOM_AUDIO_BLOCK]; /* copied, worker-only staging */
static unsigned pcm_used;
static void start_job(job_kind);
static void render_browser(void);
static bool cooperative(void *ctx){
 (void)ctx;static int64_t last;int64_t now=esp_timer_get_time();
 if(now-last>=2000){last=now;vTaskDelay(1);}return !LOAD(cancel);
}
static bool sd_lock(void){
 for(unsigned i=0;i<100&&!LOAD(cancel);i++)if(sd_spi_mutex&&xSemaphoreTake(sd_spi_mutex,pdMS_TO_TICKS(10))==pdTRUE)return true;
 return false;
}
static void *ps_allocate(void *ctx,size_t bytes){
 (void)ctx;
 if(bytes>PS_LIMIT||ps_owned>PS_LIMIT-bytes||heap_caps_get_free_size(PS_CAPS)<PS_RESERVE+bytes||heap_caps_get_largest_free_block(PS_CAPS)<bytes)return NULL;
 void *p=heap_caps_malloc(bytes,PS_CAPS);if(p)ps_owned+=bytes;return p;
}
/* Session state sizes are fixed and there are only these two allocations. */
static void ps_release(void *ctx,void *p){(void)ctx;heap_caps_free(p);}
static bool read_rom(void *ctx,void *data,size_t n){
 (void)ctx;if(!stream||n>4096||!sd_lock())return false;
 bool ok=fread(data,1,n,stream)==n;xSemaphoreGive(sd_spi_mutex);return ok;
}
static bool close_rom(void *ctx){
 (void)ctx;if(!stream)return true;
 /* Close must run even after cancellation. The handle cannot be abandoned. */
 if(!sd_spi_mutex||xSemaphoreTake(sd_spi_mutex,pdMS_TO_TICKS(1000))!=pdTRUE)return false;
 int rc=fclose(stream);stream=NULL;xSemaphoreGive(sd_spi_mutex);return rc==0;
}
static bool drain(void *ctx){
 (void)ctx;pcm_used=0;
 bool ok=doom_audio_end()==0;if(ok)audio_on=false;return ok;
}
static bool send_pcm(void *ctx,const int16_t *p,size_t n){
 (void)ctx;
 if(!p||n>369||!audio_on)return false;
 for(size_t i=0;i<n;i++){
  pcm_block[pcm_used++]=p[i];
  if(pcm_used==DOOM_AUDIO_BLOCK){
   bool accepted=false;
   for(unsigned wait=0;wait<100&&!LOAD(cancel);wait++){
    if(doom_audio_write(pcm_block,DOOM_AUDIO_BLOCK)){accepted=true;break;}
    if(!doom_audio_healthy())break;
    vTaskDelay(1); /* at least one real tick, including 100Hz configs */
   }
   if(!accepted)return false;
   pcm_used=0;
  }
 }
 return true;
}
static void worker(void *unused){
 (void)unused;result=RETRO_INVALID;
 if(kind==JOB_LIST){
  if(sd_lock()){result=retro_library_list(RETRO_SD_ROOT,offset,&page,cooperative,NULL);xSemaphoreGive(sd_spi_mutex);}
 }else{
  if(sd_lock()){result=retro_library_open(RETRO_SD_ROOT,selected,&stream);xSemaphoreGive(sd_spi_mutex);}
  if(kind==JOB_VALIDATE){if(stream&&!close_rom(NULL))result=RETRO_INVALID;}
  else if(result==RETRO_OK){
   retro_session_io io={NULL,ps_allocate,ps_release,read_rom,close_rom,cooperative,send_pcm,drain};
   retro_session_init(&session,&io);
   result=retro_session_load(&session,32768);
   if(result==RETRO_OK){audio_on=doom_audio_begin();if(!audio_on)result=RETRO_ENGINE;}
   bool was_paused=false;
   while(result==RETRO_OK&&!LOAD(cancel)){
    bool p=LOAD(paused);
    if(p!=was_paused){
     STORE(keys,0);retro_session_pause(&session,p);
     if(p){if(!drain(NULL)){STORE(retained,true);result=RETRO_ENGINE;break;}}
     else{audio_on=doom_audio_begin();if(!audio_on){result=RETRO_ENGINE;break;}}
     was_paused=p;
    }
    if(p){vTaskDelay(pdMS_TO_TICKS(10));continue;}
    int64_t before=esp_timer_get_time();
    result=retro_session_tick(&session,LOAD(keys));
    if(result!=RETRO_OK)break;
    if(xSemaphoreTake(frame_lock,0)==pdTRUE){
     memcpy(mailbox,retro_core_pixels(session.core),160*144);STORE(ready_frame,true);xSemaphoreGive(frame_lock);
    }
    int64_t remaining=16742-(esp_timer_get_time()-before);
    if(remaining>0){TickType_t ticks=pdMS_TO_TICKS((remaining+999)/1000);vTaskDelay(ticks?ticks:1);}else vTaskDelay(1);
   }
   STORE(keys,0);
   /* No completion is published until sink AND session are quiescent. A failed
    * sink close retains state, ownership and worker, refusing any restart. */
   while(retro_session_stop(&session)!=RETRO_OK||!drain(NULL)){
    STORE(retained,true);vTaskDelay(pdMS_TO_TICKS(200));
   }
   STORE(retained,false);
  }
 }
 /* Closing a cancelled loader that could not acquire SD is retried off-UI. */
 while(stream&&!close_rom(NULL)){STORE(retained,true);vTaskDelay(pdMS_TO_TICKS(200));}
 STORE(retained,false);STORE(done,true);vTaskSuspend(NULL);
}
static lv_obj_t *button(const char *text,retro_rect b,lv_event_cb_t cb,void *data){
 lv_obj_t *o=lv_btn_create(overlay);lv_obj_set_pos(o,b.x,b.y);lv_obj_set_size(o,b.w,b.h);
 lv_obj_set_style_pad_all(o,0,0);lv_obj_t *l=lv_label_create(o);lv_label_set_text(l,text);lv_obj_set_width(l,b.w-4);lv_label_set_long_mode(l,LV_LABEL_LONG_CLIP);lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_style_text_font(l,&lv_font_montserrat_12,0);lv_obj_center(l);
 if(cb)lv_obj_add_event_cb(o,cb,LV_EVENT_CLICKED,data);
 return o;
}
static void request_exit(void){
 STORE(keys,0);STORE(cancel,true);exiting=true;
 if(status)lv_label_set_text(status,"Stopping - waiting for owner");
 else if(canvas&&overlay){lv_obj_t *b=lv_obj_get_child(overlay,9);if(b)lv_label_set_text(lv_obj_get_child(b,0),"Stopping");}
}
static void drop_ui(void);
static void exit_event(lv_event_t *e){
 if(lv_event_get_code(e)!=LV_EVENT_CLICKED)return;
 request_exit();
 if(!timer&&!job){bool boot=isolated;drop_ui();if(boot){if(return_home)return_home();}else if(return_back)return_back();}
}
static void drop_ui(void){
 if(timer){lv_timer_del(timer);timer=NULL;}
 if(overlay){lv_obj_del(overlay);overlay=NULL;}status=canvas=NULL;
 if(frame_lock){vSemaphoreDelete(frame_lock);frame_lock=NULL;}
 if(surface){heap_caps_free(surface);surface=NULL;}if(mailbox){heap_caps_free(mailbox);mailbox=NULL;}ps_owned=0;
}
static void overlay_deleted(lv_event_t *e){
 if(lv_event_get_code(e)==LV_EVENT_DELETE){overlay=status=canvas=NULL;STORE(keys,0);STORE(cancel,true);exiting=true;}
}
static void make_overlay(void){
 overlay=lv_obj_create(lv_scr_act());lv_obj_remove_style_all(overlay);lv_obj_set_size(overlay,lv_disp_get_hor_res(NULL),lv_disp_get_ver_res(NULL));lv_obj_clear_flag(overlay,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_add_event_cb(overlay,overlay_deleted,LV_EVENT_DELETE,NULL);
 lv_obj_set_style_bg_color(overlay,lv_color_hex(0x0c1725),0);lv_obj_set_style_bg_opa(overlay,LV_OPA_COVER,0);
}
static void status_page(const char *text){
 lv_obj_clean(overlay);canvas=NULL;
 int w=lv_disp_get_hor_res(NULL),h=lv_disp_get_ver_res(NULL);
 status=lv_label_create(overlay);lv_obj_set_pos(status,8,8);lv_obj_set_width(status,w-16);lv_label_set_long_mode(status,LV_LABEL_LONG_WRAP);lv_label_set_text(status,text);
 button(isolated?"Exit to CYM":"Cancel",(retro_rect){8,h-48,w-16,40},exit_event,NULL);
}
static void choose(lv_event_t *e){
 if(job||lv_event_get_code(e)!=LV_EVENT_CLICKED)return;
 unsigned index=(unsigned)(uintptr_t)lv_event_get_user_data(e);if(index>=page.count)return;
 memcpy(selected,page.names[index],sizeof(selected));status_page("Validating cartridge...");start_job(JOB_VALIDATE);
}
static void page_event(lv_event_t *e){
 if(job||lv_event_get_code(e)!=LV_EVENT_CLICKED)return;
 if(lv_event_get_user_data(e)){if(offset>=8)offset-=8;}else offset+=8;
 status_page("Reading library...");start_job(JOB_LIST);
}
static void render_browser(void){
 lv_obj_clean(overlay);status=NULL;int w=lv_disp_get_hor_res(NULL),h=lv_disp_get_ver_res(NULL);
 lv_obj_t *title=lv_label_create(overlay);lv_label_set_text(title,"Retro / DMG 32KiB ROM-only");lv_obj_set_pos(title,8,4);
 /* Eight rows in a scroll list: async paging is independent of LVGL I/O. */
 lv_obj_t *list=lv_obj_create(overlay);lv_obj_set_pos(list,4,28);lv_obj_set_size(list,w-8,h-84);lv_obj_set_scroll_dir(list,LV_DIR_VER);lv_obj_set_style_pad_all(list,4,0);
 for(unsigned i=0;i<page.count;i++){
  lv_obj_t *o=lv_btn_create(list);lv_obj_set_pos(o,0,i*40);lv_obj_set_size(o,w-32,36);lv_obj_t *label=lv_label_create(o);lv_label_set_text(label,page.names[i]);lv_obj_set_width(label,w-56);lv_label_set_long_mode(label,LV_LABEL_LONG_CLIP);lv_obj_center(label);lv_obj_add_event_cb(o,choose,LV_EVENT_CLICKED,(void *)(uintptr_t)i);
 }
 if(!page.count){lv_obj_t *l=lv_label_create(list);lv_label_set_text(l,"No .gb files in /retro/gb");}
 button("Cancel",(retro_rect){4,h-48,w/3-6,40},exit_event,NULL);
 if(offset)button("Previous",(retro_rect){w/3+2,h-48,w/3-6,40},page_event,(void*)1);
 if(page.more)button("Next",(retro_rect){w*2/3+2,h-48,w/3-6,40},page_event,NULL);
}
static void update(lv_timer_t *t){
 (void)t;
 if(job&&LOAD(done)&&eTaskGetState(job)==eSuspended){
  vTaskDelete(job);job=NULL;
  if(exiting){bool boot=isolated;drop_ui();if(boot){if(return_home)return_home();}else if(return_back)return_back();return;}
  if(kind==JOB_LIST){if(result==RETRO_OK)render_browser();else status_page("SD library unavailable. Use /retro/gb/*.gb.");}
  else if(kind==JOB_VALIDATE){
   if(result==RETRO_OK){const char *why=record_launch?record_launch(selected):"Launch unavailable";status_page(why?why:"Reboot did not occur");}
   else status_page(result==RETRO_UNSUPPORTED?"Unsupported cartridge. DMG type00 / 32KiB / no RAM only.":"Invalid cartridge or SD read error.");
  }else status_page(result==RETRO_UNSUPPORTED?"Unsupported DMG cartridge: type00 / 32KiB / no RAM only.":
       result==RETRO_MEMORY?"Core PSRAM allocation refused. Exit returns to CYM.":
       result==RETRO_INVALID?"Invalid cartridge or SD read error. Exit returns to CYM.":
       result==RETRO_ENGINE?"Core / codec output stopped. Exit returns to CYM.":"Session ended. Exit returns to CYM.");
 }
 if(exiting&&!job){bool boot=isolated;drop_ui();if(boot){if(return_home)return_home();}else if(return_back)return_back();return;}
 if(LOAD(retained)){
  if(status)lv_label_set_text(status,"Waiting for SD/audio stop - memory retained");
  else if(canvas&&overlay){lv_obj_t *b=lv_obj_get_child(overlay,9);if(b)lv_label_set_text(lv_obj_get_child(b,0),"Waiting");}
 }
 if(canvas&&LOAD(ready_frame)&&xSemaphoreTake(frame_lock,0)==pdTRUE){
  retro_target_scale(&layout,mailbox,surface,(size_t)layout.view.w*layout.view.h);
#if LV_COLOR_16_SWAP
  for(int i=0;i<layout.view.w*layout.view.h;i++)surface[i]=(surface[i]>>8)|(surface[i]<<8);
#endif
  STORE(ready_frame,false);xSemaphoreGive(frame_lock);lv_obj_invalidate(canvas);
 }
}
static void start_job(job_kind k){
 if(job)return;
 if(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<INTERNAL_RESERVE+INTERNAL_START_BUDGET||heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<8192){status_page("Internal memory admission refused");return;}
 kind=k;STORE(cancel,false);STORE(done,false);STORE(retained,false);result=RETRO_OK;
 if(xTaskCreate(worker,"cym_retro",4096,NULL,2,&job)!=pdPASS){job=NULL;status_page("Cannot allocate Retro worker");}
}
void retro_target_configure(const char *(*launch)(const char *),void (*back)(void)){record_launch=launch;return_back=back;}
void retro_target_browser(void){
 if(overlay||job)return;
 isolated=false;exiting=false;offset=0;STORE(keys,0);make_overlay();status_page("Reading library...");timer=lv_timer_create(update,20,NULL);
 if(!timer){status_page("Cannot allocate timer - use Settings Back");return;}start_job(JOB_LIST);
}
void retro_target_boot(const char *name,bool sd_ready,void (*home)(void)){
 isolated=true;exiting=false;return_home=home;STORE(keys,0);STORE(paused,false);controls_held=0;ps_owned=0;
 make_overlay();timer=lv_timer_create(update,20,NULL);status_page("Loading cartridge...");
 game_selection selection;
 if(!timer||!sd_ready||!game_selection_make(&selection,name)||!retro_target_layout(lv_disp_get_hor_res(NULL),lv_disp_get_ver_res(NULL),&layout)){status_page("SD / selection / display unavailable. Exit returns to CYM.");return;}
 memcpy(selected,selection.name,sizeof(selected));
 size_t pixels=(size_t)layout.view.w*layout.view.h;
 /* Admit complete fixed CPU-only buffers together, plus future core/ROM. */
 size_t total=160*144+pixels*2+32768+retro_core_bytes()+8*DOOM_AUDIO_BLOCK*sizeof(int16_t);
 if(total>PS_LIMIT||heap_caps_get_free_size(PS_CAPS)<PS_RESERVE+total||heap_caps_get_largest_free_block(PS_CAPS)<pixels*2){status_page("PSRAM admission refused - no internal fallback");return;}
 mailbox=ps_allocate(NULL,160*144);surface=ps_allocate(NULL,pixels*2);frame_lock=xSemaphoreCreateMutex();
 if(!mailbox||!surface||!frame_lock){status_page("PSRAM / frame mutex allocation failed");return;}
 memset(surface,0,pixels*2);lv_obj_clean(overlay);status=NULL;
 canvas=lv_canvas_create(overlay);lv_canvas_set_buffer(canvas,surface,layout.view.w,layout.view.h,LV_IMG_CF_TRUE_COLOR);lv_obj_set_pos(canvas,layout.view.x,layout.view.y);
 static const char *labels[10]={"UP","DOWN","<",">","A","B","Start","Select","Pause","Exit"};
 for(unsigned i=0;i<10;i++)button(labels[i],layout.button[i],NULL,NULL);
 start_job(JOB_RUN);
}
bool retro_target_exclusive(void){return isolated;}
bool retro_target_active(void){return overlay||job;}
bool retro_target_touch_snapshot(const int *x,const int *y,unsigned n){
 if(!isolated||!canvas||!job)return false;
 unsigned k=retro_target_keys(&layout,x,y,n);unsigned rising=k&~controls_held;controls_held=k;
 if(rising&512){request_exit();return true;}
 if(rising&256){
  STORE(paused,!LOAD(paused));STORE(keys,0);
  lv_obj_t *pause=lv_obj_get_child(overlay,9);
  if(pause)lv_label_set_text(lv_obj_get_child(pause,0),LOAD(paused)?"Resume":"Pause");
 }
 STORE(keys,LOAD(paused)||LOAD(cancel)?0:k&255);
 return true;
}
void retro_target_screen_stop(void){STORE(keys,0);controls_held=0;if(overlay)request_exit();}
