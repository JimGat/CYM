/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#include "retro_library.h"
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#ifndef PATH_MAX
#define PATH_MAX 1024
#endif
static bool filename(const char *s){
 if(!s)return false;
 size_t n=strnlen(s,RETRO_NAME_BYTES);
 if(n<4||n>=RETRO_NAME_BYTES||s[0]==46)return false;
 /* ASCII separator/control rejection before constructing a single component. */
 for(size_t i=0;i<n;i++)if((unsigned char)s[i]<32||s[i]==47||s[i]==92)return false;
 return s[n-3]==46&&(s[n-2]==103||s[n-2]==71)&&(s[n-1]==98||s[n-1]==66);
}
static int confined_stat(const char *path,struct stat *st){
#ifdef ESP_PLATFORM
 /* Installed IDF FAT VFS has no symlinks/lstat. Mount belongs to isolated SD
  * initialization, never a caller-selected filesystem. */
 return stat(path,st);
#else
 return lstat(path,st);
#endif
}
static bool root_path(const char *root,char *canonical){
 struct stat st;
 #ifdef ESP_PLATFORM
 if(!root||strcmp(root,RETRO_SD_ROOT)||confined_stat(root,&st)||!S_ISDIR(st.st_mode))return false;
 memcpy(canonical,RETRO_SD_ROOT,sizeof(RETRO_SD_ROOT));return true;
#else
 return root&&root[0]==47&&confined_stat(root,&st)==0&&S_ISDIR(st.st_mode)&&realpath(root,canonical)!=NULL;
#endif
}
static bool file_path(const char *root,const char *name,char *path){
 if(!filename(name))return false;
 int n=snprintf(path,PATH_MAX,"%s/%s",root,name);if(n<0||n>=PATH_MAX)return false;
 struct stat st;return confined_stat(path,&st)==0&&S_ISREG(st.st_mode);
}
retro_result retro_library_list(const char *root,unsigned offset,retro_library_page *page,bool (*cooperate)(void *),void *ctx){
 if(!page)return RETRO_INVALID;
 memset(page,0,sizeof(*page));if(offset>=65536)return RETRO_INVALID;
 char canonical[PATH_MAX];if(!root_path(root,canonical))return RETRO_INVALID;
 DIR *dir=opendir(canonical);if(!dir)return RETRO_INVALID;
 unsigned visited=0,accepted=0;retro_result result=RETRO_OK;struct dirent *e;
 while((e=readdir(dir))!=NULL){
  if(++visited>65536){result=RETRO_INVALID;break;}
  if(cooperate&&!cooperate(ctx)){result=RETRO_CANCELLED;break;}
  char path[PATH_MAX];if(!file_path(canonical,e->d_name,path))continue;
  if(accepted++<offset)continue;
  if(page->count==RETRO_PAGE_SIZE){page->more=true;break;}
  snprintf(page->names[page->count++],RETRO_NAME_BYTES,"%s",e->d_name);
 }
 if(closedir(dir)!=0)result=RETRO_INVALID;
 if(result!=RETRO_OK)memset(page,0,sizeof(*page));
 return result;
}
retro_result retro_library_open(const char *root,const char *name,FILE **out){
 if(!out)return RETRO_INVALID;
 *out=NULL;char canonical[PATH_MAX],path[PATH_MAX];
 if(!root_path(root,canonical)||!file_path(canonical,name,path))return RETRO_INVALID;
 struct stat st;
#ifdef ESP_PLATFORM
 /* Use FILE ownership, not tracked FD followed by an untracked fdopen close.
  * Installed FAT VFS has no symbolic links. Root/mount are fixed by startup. */
 FILE *f=fopen(path,"rb");if(!f)return RETRO_INVALID;
 if(fstat(fileno(f),&st)||!S_ISREG(st.st_mode)||st.st_size!=32768){fclose(f);return RETRO_INVALID;}
#else
 int flags=O_RDONLY;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(path,flags);if(fd<0)return RETRO_INVALID;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size!=32768){close(fd);return RETRO_INVALID;}
 FILE *f=fdopen(fd,"rb");if(!f){close(fd);return RETRO_INVALID;}
#endif
 uint8_t header[0x150];retro_result result=RETRO_INVALID;
 if(fread(header,1,sizeof(header),f)==sizeof(header))result=retro_validate(header,sizeof(header),(size_t)st.st_size);
 if(result!=RETRO_OK||fseek(f,0,SEEK_SET)!=0){fclose(f);return result==RETRO_OK?RETRO_INVALID:result;}
 *out=f;return RETRO_OK;
}
