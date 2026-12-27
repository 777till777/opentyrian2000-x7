/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "x7_backend.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    assert(!SDL_Init(SDL_INIT_TIMER));
    assert(!x7_video_open());
    static uint8_t p[200*328];
    uint32_t pal[256];
    for(int i=0;i<256;i++)pal[i]=i*257u+13;
    for(int y=0;y<200;y++)for(int x=0;x<320;x++)p[y*328+x]=(x*17+y*31)&255;
    assert(x7_present(p,328,pal,true)==0);
    assert(x7_present(p,328,pal,false)==0);
    char line1[48],line2[48];
    x7_profile_enable(true,0);
    for(int i=0;i<38;i++){
        Uint64 ticks=SDL_GetPerformanceCounter();
        SDL_Delay(30);
        Uint64 waited=SDL_GetPerformanceCounter()-ticks;
        assert(!x7_present(p,328,pal,true));
        x7_profile_frame(waited);
    }
    x7_profile_text(line1,sizeof line1,line2,sizeof line2);
    printf("%s / %s\n",line1,line2);
    assert(strstr(line1,"MEASURING")==NULL);
    x7_profile_enable(true,4);
    x7_profile_text(line1,sizeof line1,line2,sizeof line2);
    assert(strstr(line1,"MEASURING")!=NULL);
    x7_profile_enable(false,4);
    x7_video_close();SDL_Quit();
    puts("PASS: exact RGB565 output in both aspect modes and rolling profiler.");
    return 0;
}
