/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Capture guide frames only; all other frames are accepted without output. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned count=0;
int video_drivers_init(void){return 1;}
int video_driver_disp_frame(void *pixels,int w,int h,int pitch){
 if(w!=320||(h!=200&&h!=240)||pitch!=640)return -1;
 uint16_t *p=pixels;
 if(p[0]==0x0843 && p[(h*12/200)*320+8]==0x1948){
  const char *dir=getenv("GUIDE_CAPTURE_DIR");
  if(dir){char path[512];snprintf(path,sizeof path,"%s/page-%03u.ppm",dir,++count);FILE *f=fopen(path,"wb");if(!f)return -1;fprintf(f,"P6\n%d %d\n255\n",w,h);for(int i=0;i<w*h;i++){unsigned v=p[i];fputc(((v>>11)&31)*255/31,f);fputc(((v>>5)&63)*255/63,f);fputc((v&31)*255/31,f);}fclose(f);}
 }
 return 0;
}
void video_driver_deinit(void){}
int sound_driver_init(void *dev,int rate,int channels){(void)dev;(void)rate;(void)channels;return 0;}
int sound_driver_playframe(const void *p,int frames){(void)p;return frames;}
int sound_driver_deinit(void){return 0;}
