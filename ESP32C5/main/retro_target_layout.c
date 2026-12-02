/* SPDX-License-Identifier: MIT; Copyright (c) 2026 JimGat */
#include "retro_target_layout.h"
bool retro_rect_overlap(retro_rect a,retro_rect b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
bool retro_target_layout(int w,int h,retro_layout *l){
 if(!l)return false;
 if(w==480&&h==320)*l=(retro_layout){{80,16,320,288},{{22,100,34,36},{22,180,34,36},{4,140,34,36},{42,140,34,36},{404,110,72,44},{404,162,72,44},{4,12,72,36},{4,268,72,36},{404,12,72,40},{404,268,72,36}}};
 else if(w==320&&h==240)*l=(retro_layout){{60,48,200,180},{{18,96,24,28},{18,160,24,28},{4,128,24,28},{32,128,24,28},{264,100,52,44},{264,156,52,44},{4,4,72,36},{80,4,72,36},{156,4,76,36},{236,4,80,36}}};
 else return false;
 return true;
}
unsigned retro_target_keys(const retro_layout *l,const int *x,const int *y,unsigned n){
 static const unsigned bits[10]={64,128,32,16,1,2,8,4,256,512};unsigned keys=0;
 if(!l||!x||!y)return 0;
 for(unsigned i=0;i<n&&i<2;i++)for(unsigned j=0;j<10;j++){retro_rect b=l->button[j];if(x[i]>=b.x&&x[i]<b.x+b.w&&y[i]>=b.y&&y[i]<b.y+b.h)keys|=bits[j];}
 return keys;
}
uint16_t retro_target_color(unsigned i){static const uint16_t colors[4]={0xe7fa,0x9e66,0x4b6c,0x10c3};return colors[i&3];}
bool retro_target_scale(const retro_layout *l,const uint8_t *p,uint16_t *out,size_t cap){
 if(!l||!p||!out||l->view.w<=0||l->view.h<=0||(size_t)l->view.w*l->view.h>cap)return false;
 for(int y=0;y<l->view.h;y++)for(int x=0;x<l->view.w;x++)out[y*l->view.w+x]=retro_target_color(p[(y*144/l->view.h)*160+x*160/l->view.w]);
 return true;
}
