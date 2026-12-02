/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#include "retro_library.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static bool cancel(void *p){(void)p;return false;}
int main(int argc,char **argv){assert(argc==2);retro_library_page page;
 assert(retro_library_list(argv[1],0,&page,NULL,NULL)==RETRO_OK);assert(page.count==8&&page.more);
 assert(retro_library_list(argv[1],8,&page,NULL,NULL)==RETRO_OK);assert(page.count==2&&!page.more);
 assert(retro_library_list(argv[1],65536,&page,NULL,NULL)==RETRO_INVALID);
 assert(retro_library_list(argv[1],0,&page,cancel,NULL)==RETRO_CANCELLED);
 FILE *f=NULL;assert(retro_library_open(argv[1],"0.gb",&f)==RETRO_OK&&f);assert(ftell(f)==0);assert(fclose(f)==0);
 const char *bad[]={"../0.gb","/0.gb","x/0.gb","x\\0.gb",".gb","linked.gb","directory.gb","bad.gb","missing.gb","0.zip","bad\n.gb"};
 for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++){f=NULL;assert(retro_library_open(argv[1],bad[i],&f)!=RETRO_OK);assert(!f);}
 puts("library: bounded pages, root confinement, actual files/symlink/directory/truncation/cancel PASS");return 0;}
