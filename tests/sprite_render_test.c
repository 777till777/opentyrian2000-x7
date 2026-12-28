/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Synthetic compressed sprites, no game assets. Link src/sprite.c with
 * a copy (sprite_reference.c) of the original 1.2-alpha Sprite2 draw entry
 * points renamed old_*. */
#include "sprite.h"
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

SDL_Surface *VGAScreen;
#define DECL(name) void old_##name(SDL_Surface *,int,int,Sprite2_array,unsigned int)
#define DECL_F(name) void old_##name(SDL_Surface *,int,int,Sprite2_array,unsigned int,Uint8)
DECL(blit_sprite2); DECL(blit_sprite2_clip); DECL(blit_sprite2_blend); DECL(blit_sprite2_darken);
DECL_F(blit_sprite2_filter); DECL_F(blit_sprite2_filter_clip);
DECL(blit_sprite2x2); DECL(blit_sprite2x2_clip); DECL(blit_sprite2x2_blend); DECL(blit_sprite2x2_darken);
DECL_F(blit_sprite2x2_filter); DECL_F(blit_sprite2x2_filter_clip);

static unsigned rng=1;
static unsigned rnd(void){rng=rng*1664525u+1013904223u;return rng>>8;}
static union { Uint16 align; Uint8 bytes[65535]; } sheet;
static Sprite2_array make_sheet(void)
{
    unsigned off=2*24;
    for(unsigned n=0;n<24;n++){
        unsigned start=off;
        sheet.bytes[n*2]=off&255;sheet.bytes[n*2+1]=off>>8;
        for(unsigned y=0;y<14;y++){
            unsigned x=0;
            while(x<12){
                unsigned skip=rnd()%(13-x);
                unsigned left=12-x-skip;
                if(!left){sheet.bytes[off++]=skip; x=12; break;}
                unsigned count=1+rnd()%left;
                sheet.bytes[off++]=(count<<4)|skip;
                for(unsigned j=0;j<count;j++) sheet.bytes[off++]=(rnd()%5)?(Uint8)rnd():0;
                x+=skip+count;
                if(x==12)sheet.bytes[off++]=0;
            }
        }
        sheet.bytes[off++]=15;
        if(off-start<15)abort();
    }
    Sprite2_array a={off,sheet.bytes,NULL,0}; x7_sprite2_prepare(&a);
    if (a.x7_fast_count != 24) abort();
    for (unsigned n=0;n<24;n++) if (!a.x7_fast_12x14[n]) abort();
    return a;
}
static Sprite2_array nonstandard_sheet(void)
{
    unsigned off=48;
    for(unsigned n=0;n<24;n++){
        sheet.bytes[n*2]=off&255; sheet.bytes[n*2+1]=off>>8;
        for(unsigned y=0;y<(n%3==0?18u:14u);y++){
            unsigned count=n%3==1?14:9;
            sheet.bytes[off++]=count<<4;
            for(unsigned j=0;j<count;j++)sheet.bytes[off++]=(Uint8)rnd();
            sheet.bytes[off++]=0;  /* x is deliberately not 12 on transition */
        }
        sheet.bytes[off++]=15;
    }
    Sprite2_array a={off,sheet.bytes,NULL,0}; x7_sprite2_prepare(&a);
    if (a.x7_fast_count!=24)abort();
    for(unsigned n=0;n<24;n++)if(a.x7_fast_12x14[n])abort();
    return a;
}
static void test_invalid_cache(void)
{
    Uint8 truncated[]={2,0,0xf0,42}; /* command claims 15 literals; no terminator */
    Sprite2_array a={sizeof truncated,truncated,NULL,0};
    x7_sprite2_prepare(&a);
    if(a.x7_fast_count!=1 || a.x7_fast_12x14[0])abort();
    free(a.x7_fast_12x14);
    Uint8 broken[]={3,0,15}; /* invalid odd table offset */
    a=(Sprite2_array){sizeof broken,broken,NULL,0};
    x7_sprite2_prepare(&a);
    if(a.x7_fast_count || a.x7_fast_12x14)abort();
    /* A long malformed stream cannot escape the recorded sheet bytes. */
    static const Uint8 short_odd[]={2,0,0xff,1,2,3,4};
    a=(Sprite2_array){sizeof short_odd,NULL,NULL,0};
    a.data=malloc(a.size);
    if(!a.data)abort();
    memcpy(a.data,short_odd,a.size);
    x7_sprite2_prepare(&a);
    if(a.x7_fast_count!=1 || a.x7_fast_12x14[0])abort();
    free_sprite2s(&a);
    if(a.data || a.size || a.x7_fast_12x14 || a.x7_fast_count)abort();
    /* Reuse the same owning struct after free, as enemy banks do. */
    a.size=3; a.data=malloc(a.size); if(!a.data)abort();
    a.data[0]=2; a.data[1]=0; a.data[2]=15;
    x7_sprite2_prepare(&a);
    if(a.x7_fast_count!=1 || !a.x7_fast_12x14[0])abort();
    x7_sprite2_fast_enabled=false;
    x7_sprite2_prepare(&a);
    if(a.x7_fast_count || a.x7_fast_12x14)abort();
    x7_sprite2_fast_enabled=true;
    x7_sprite2_prepare(&a);
    if(a.x7_fast_count!=1 || !a.x7_fast_12x14[0])abort();
    free_sprite2s(&a);
    free_sprite2s(&a);
    if(a.data || a.size || a.x7_fast_12x14 || a.x7_fast_count)abort();
}
static void draw(bool old, int mode, SDL_Surface *s, int x,int y,Sprite2_array a,unsigned index, Uint8 f) {
#define DO(n) if(old)old_##n(s,x,y,a,index);else n(s,x,y,a,index)
#define DO_F(n) if(old)old_##n(s,x,y,a,index,f);else n(s,x,y,a,index,f)
    switch(mode){
      case 0: DO(blit_sprite2); break;
      case 1: DO(blit_sprite2_clip); break;
      case 2: DO(blit_sprite2_blend); break;
      case 3: DO(blit_sprite2_darken); break;
      case 4: DO_F(blit_sprite2_filter); break;
      case 5: DO_F(blit_sprite2_filter_clip); break;
      case 6: DO(blit_sprite2x2); break;
      case 7: DO(blit_sprite2x2_clip); break;
      case 8: DO(blit_sprite2x2_blend); break;
      case 9: DO(blit_sprite2x2_darken); break;
      case 10: DO_F(blit_sprite2x2_filter); break;
      case 11: DO_F(blit_sprite2x2_filter_clip); break;
    }
#undef DO
#undef DO_F
}
static double bench(bool old,int mode,SDL_Surface *s,Sprite2_array a){
    clock_t start=clock();
    for(unsigned n=0;n<800000;n++){
        int x=(n*13)%305, y=(n*7)%185;
        draw(old,mode,s,x,y,a,1+n%4,(Uint8)n);
    }
    return (clock()-start)*1000.0/CLOCKS_PER_SEC;
}
int main(void){
    if(SDL_Init(SDL_INIT_TIMER))return 1;
    SDL_Surface *old=SDL_CreateRGBSurface(0,317,200,8,0,0,0,0);
    SDL_Surface *now=SDL_CreateRGBSurface(0,317,200,8,0,0,0,0);
    SDL_Surface *vga=SDL_CreateRGBSurface(0,300,200,8,0,0,0,0);
    if(!old||!now||!vga)return 2;
    unsigned size=old->h*old->pitch;
    Sprite2_array a=make_sheet();
    for(unsigned i=0;i<1200;i++){
        int x=(int)(rnd()%400)-40, y=(int)(rnd()%250)-25;
        if(i%10==0) {x=(int)(rnd()%32)-16;y=(int)(rnd()%2)?-1:199;}
        if(i%11==0) {x=old->pitch-12; y=old->h-14;}
        if(i%13==0) {x=old->pitch-12; y=old->h-15;}
        if(i%17==0) {x=old->pitch-13; y=old->h-14;}
        Uint8 filter=rnd();unsigned index=1+rnd()%4;
        if(i%50==0){free(a.x7_fast_12x14);a=(i%100?nonstandard_sheet():make_sheet());}
        for(unsigned mode=0;mode<12;mode++){
            for(unsigned j=0;j<size;j++)((Uint8*)old->pixels)[j]=(Uint8)rnd();
            memcpy(now->pixels,old->pixels,size);
            VGAScreen=i%2?vga:old;draw(true,mode,old,x,y,a,index,filter);
            VGAScreen=i%2?vga:now;draw(false,mode,now,x,y,a,index,filter);
            if(memcmp(old->pixels,now->pixels,size)){
                fprintf(stderr,"FAIL i=%u mode=%u x=%d y=%d\n",i,mode,x,y);return 3;
            }
        }
    }
    printf("PASS: 14400 whole-frame pixel comparisons, valid and nonstandard geometry, 12 entry points, different pitches and edge coordinates.\n");
    test_invalid_cache();
    free(a.x7_fast_12x14);a=make_sheet();
    VGAScreen=now;
    const char *modes[]={"opaque","opaque clipped","blend","darken","filter","filter clipped"};
    for(int mode=0;mode<2;mode++){
        double prev[3],next[3];
        for(unsigned i=0;i<3;i++){
            if(i%2==0){prev[i]=bench(true,mode,now,a);next[i]=bench(false,mode,now,a);}
            else {next[i]=bench(false,mode,now,a);prev[i]=bench(true,mode,now,a);}
        }
        for(unsigned i=0;i<3;i++)for(unsigned j=i+1;j<3;j++){
            if(prev[i]>prev[j]){double t=prev[i];prev[i]=prev[j];prev[j]=t;}
            if(next[i]>next[j]){double t=next[i];next[i]=next[j];next[j]=t;}
        }
        printf("%s 800000 sprites (CPU-time median of 3): old %.1fms new %.1fms speedup %.2fx\n",
            modes[mode],prev[1],next[1],prev[1]/next[1]);
    }
    free(a.x7_fast_12x14);SDL_FreeSurface(old);SDL_FreeSurface(now);SDL_FreeSurface(vga);SDL_Quit();return 0;
}
