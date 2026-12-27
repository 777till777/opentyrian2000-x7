/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Deterministic frame verification for both aspect modes and padded pitch. */
#include <stdint.h>
#include <stdio.h>
static int n;
int video_drivers_init(void){return 1;}
int video_driver_disp_frame(void *data,int w,int h,int pitch)
{
    if(w!=320||(h!=200&&h!=240)||pitch!=640)return -1;
    if(n++==0 || n==2){
        uint16_t *p=data;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            unsigned sy=h==240?y*5/6:y;
            unsigned index=(x*17+sy*31)&255;
            uint16_t want=(uint16_t)(index*257u+13);
            if(p[y*w+x]!=want){fprintf(stderr,"pixel mismatch %d %d\n",x,y);return -1;}
        }
    }
    return 0;
}
void video_driver_deinit(void){}
int sound_driver_init(void *p,int r,int c){(void)p;(void)r;(void)c;return 0;}
int sound_driver_playframe(const void *p,int n){(void)p;return n;}
int sound_driver_deinit(void){return 0;}
