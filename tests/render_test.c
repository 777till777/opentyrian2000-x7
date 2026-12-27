/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Compare all optimized scanline modes with 1.0's pixel renderer using
 * synthetic tile data. No game files or original graphics/audio needed. */
#include "backgrnd.h"
#include <SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void original(SDL_Surface *surface, int x, int y, Uint8 **map, int blend)
{
    Uint8 *pixels = (Uint8 *)surface->pixels + y * surface->pitch + x;
    Uint8 *lo = surface->pixels, *hi = lo + surface->h * surface->pitch;
    for (int row=0; row<28; row++)
    {
        if (pixels+12*24<lo) {pixels+=surface->pitch; continue;}
        for (int tile=0;tile<12;tile++)
        {
            Uint8 *data=map[tile];
            if (!data) {pixels+=24;continue;}
            data+=row*24;
            for(int j=0;j<24;j++)
            {
                if(pixels>=hi) return;
                if(pixels>=lo && *data)
                    *pixels=blend?(*data&0xf0)|(((*pixels&15)+(*data&15))/2):*data;
                pixels++;data++;
            }
        }
        pixels+=surface->pitch-12*24;
    }
}
static unsigned rng=1;
static unsigned rnd(void){rng=rng*1664525u+1013904223u;return rng>>8;}
typedef void (*render_fn)(SDL_Surface *,int,int,Uint8 **);
static void original_alpha(SDL_Surface *s,int x,int y,Uint8 **m){original(s,x,y,m,0);}
static void original_blend(SDL_Surface *s,int x,int y,Uint8 **m){original(s,x,y,m,1);}
static double bench(render_fn f,SDL_Surface *s,Uint8 **m)
{
    Uint64 start=SDL_GetPerformanceCounter();
    for(int i=0;i<150;i++) {
        SDL_FillRect(s,NULL,0);
        for(int r=-1;r<7;r++) f(s,(i%25)-12,(r*28)+i%28,m);
    }
    return (SDL_GetPerformanceCounter()-start)*1000.0/SDL_GetPerformanceFrequency()/150;
}
int main(void)
{
    assert(SDL_Init(SDL_INIT_TIMER)==0);
    SDL_Surface *old=SDL_CreateRGBSurface(0,320,200,8,0,0,0,0);
    SDL_Surface *now=SDL_CreateRGBSurface(0,320,200,8,0,0,0,0);
    assert(old && now && old->pitch==now->pitch);
    static Uint8 tiles[12][24*28]; Uint8 *map[12];
    for(int n=0;n<12;n++) {
       for(int j=0;j<24*28;j++){unsigned r=rnd();tiles[n][j]=r%4?(Uint8)(r>>8):0;}
       map[n]=tiles[n];
    }
    for(int i=0;i<1800;i++) {
        int x=(int)(rnd()%401)-200,y=(int)(rnd()%270)-40;
        for(int n=0;n<12;n++) map[n]=rnd()%4?tiles[n]:NULL;
        for(int mode=0;mode<3;mode++) {
            Uint8 *p=old->pixels;
            for(int z=0;z<old->pitch*old->h;z++)p[z]=mode==2?0:(Uint8)rnd();
            memcpy(now->pixels,old->pixels,old->pitch*old->h);
            original(old,x,y,map,mode==1);
            if(mode==2)x7_blit_background_row_base(now,x,y,map);
            else if(mode==1)blit_background_row_blend(now,x,y,map);
            else blit_background_row(now,x,y,map);
            if(memcmp(old->pixels,now->pixels,old->pitch*old->h)){
                fprintf(stderr,"pixel mismatch: x=%d y=%d mode=%d\n",x,y,mode);return 1;
            }
        }
    }
    puts("PASS: 5400 randomized pixel comparisons (opaque, alpha and blend).");
    for(int n=0;n<12;n++) map[n]=tiles[n];
    printf("MIPS synthetic per-background frame ms: old %.3f base %.3f alpha %.3f blend old %.3f new %.3f\n",
        bench(original_alpha,old,map),bench(x7_blit_background_row_base,now,map),
        bench(blit_background_row,now,map),bench(original_blend,old,map),
        bench(blit_background_row_blend,now,map));
    SDL_FreeSurface(old);SDL_FreeSurface(now);SDL_Quit();return 0;
}
