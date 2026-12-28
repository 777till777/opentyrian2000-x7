/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Synthetic sample regression; no game audio or assets. */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#define N 96000
static uint64_t start,total;
static unsigned n,errors,started,shortwrites,underruns;
static int16_t value(uint32_t i){return (int16_t)(1000+(i*73u)%9000u);}
static uint64_t nowus(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000+t.tv_nsec/1000;}
static void sleepus(uint64_t us){struct timespec t={us/1000000,(us%1000000)*1000};while(nanosleep(&t,&t)<0&&errno==EINTR){}}
int video_drivers_init(void){return 1;}
int video_driver_disp_frame(void *p,int w,int h,int pitch){(void)p;(void)w;(void)h;(void)pitch;return 0;}
void video_driver_deinit(void){}
int sound_driver_init(void *p,int rate,int channels){(void)p;if(rate!=48000||channels!=2)return -1;start=nowus();return 0;}
int sound_driver_playframe(const void *p,int frames){
 if(frames>137){frames=137;shortwrites++;}
 const int16_t *s=p;
 for(int i=0;i<frames;i++){
  if(s[i*2]!=s[i*2+1])errors++;
  if(!started&&s[i*2])started=1;
  if(started&&n<N){if(s[i*2]!=value(n))errors++;n++;}
  else if(s[i*2])errors++;
 }
 uint64_t now=nowus(), consumed=(now-start)*48/1000;
 if(consumed>total){if(total)underruns++;start=now;total=0;consumed=0;}
 if(total-consumed+frames>2880)sleepus((total-consumed+frames-2880)*1000/48);
 total+=frames;
 return frames;
}
int sound_driver_deinit(void){
 printf("samples=%u incorrect=%u shortwrites=%u buffer_underruns=%u\n",n,errors,shortwrites,underruns);
 if(n!=N||errors||!shortwrites)exit(3);
 return 0;
}
