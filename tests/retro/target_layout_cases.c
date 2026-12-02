#include "retro_target_layout.h"
#include <assert.h>
int main(void){for(int board=0;board<2;board++){int w=board?480:320,h=board?320:240;retro_layout l;assert(retro_target_layout(w,h,&l));
 assert(l.view.w*144==l.view.h*160);assert(l.view.x>=0&&l.view.y>=0&&l.view.x+l.view.w<=w&&l.view.y+l.view.h<=h);
 if(board){assert(l.view.w==320&&l.view.h==288);}
 for(unsigned i=0;i<10;i++){retro_rect a=l.button[i];assert(a.x>=0&&a.y>=0&&a.w>=24&&a.h>=24&&a.x+a.w<=w&&a.y+a.h<=h);assert(!retro_rect_overlap(a,l.view));for(unsigned j=0;j<i;j++)assert(!retro_rect_overlap(a,l.button[j]));}
 int x[2]={l.button[0].x+1,l.button[4].x+1},y[2]={l.button[0].y+1,l.button[4].y+1};assert(retro_target_keys(&l,x,y,2)==(64|1));assert(!retro_target_keys(&l,x,y,0));
 unsigned char pixels[160*144];unsigned short out[320*288];for(unsigned i=0;i<sizeof(pixels);i++)pixels[i]=i%4;assert(retro_target_scale(&l,pixels,out,sizeof(out)/2));assert(out[0]==retro_target_color(0));assert(out[l.view.w*l.view.h-1]==retro_target_color(pixels[sizeof(pixels)-1]));assert(!retro_target_scale(&l,pixels,out,1));
 }return 0;}
