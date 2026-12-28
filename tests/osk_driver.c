/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Asset-independent test driver: captures a keyboard frame as PPM. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static int frames;
int video_drivers_init(void) { return 1; }
int video_driver_disp_frame(void *pixels,int w,int h,int pitch)
{
    if(w!=320 || (h!=200 && h!=240) || pitch!=640) return -1;
    const char *path=getenv("X7_OSK_CAPTURE");
    const char *which=getenv("X7_OSK_CAPTURE_FRAME");
    if(path && ++frames==(which?atoi(which):2)) {
        FILE *f=fopen(path,"wb"); if(!f)return -1;
        fprintf(f,"P6\n%d %d\n255\n",w,h);
        uint16_t *p=pixels;
        for(int i=0;i<w*h;i++){
            unsigned v=p[i];
            fputc(((v>>11)&31)*255/31,f);
            fputc(((v>>5)&63)*255/63,f);
            fputc((v&31)*255/31,f);
        }
        fclose(f);
    }
    return 0;
}
void video_driver_deinit(void) {}
int sound_driver_init(void *dev,int rate,int channels){(void)dev;(void)rate;(void)channels;return 0;}
int sound_driver_playframe(const void *p,int frames){(void)p;return frames;}
int sound_driver_deinit(void){return 0;}
