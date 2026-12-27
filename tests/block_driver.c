/* SPDX-License-Identifier: GPL-2.0-or-later */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <errno.h>
static uint64_t start_us, base_us, written; static unsigned calls, early_calls, underflow; static double last_queue;
static uint64_t nowus(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return (uint64_t)t.tv_sec*1000000+(uint64_t)t.tv_nsec/1000; }
static void sleepus(uint64_t us){ struct timespec t={us/1000000, (us%1000000)*1000}; while(nanosleep(&t,&t)<0 && errno==EINTR) {} }
int video_drivers_init(void){return 1;}
int video_driver_disp_frame(void *pix, int w, int h, int pitch){(void)pix; return w==320&&h==240&&pitch==640 ? 0:-1;}
void video_driver_deinit(void){}
int sound_driver_init(void *dev,int rate,int chan){(void)dev;if(rate!=48000||chan!=2)return -1; start_us=nowus();base_us=start_us;written=0;calls=early_calls=underflow=0;return 0;}
int sound_driver_playframe(const void *data,int frames){
  const int16_t *s=data; for(int i=0;i<2*frames;i++) if(s[i])return -1;
  uint64_t now=nowus(); if(now-start_us<20000)early_calls++;
  if (calls==0) base_us=now;
  uint64_t consumed=(now-base_us)*48/1000;
  if(consumed>written){ if(calls)underflow++; base_us=now;written=0;consumed=0; }
  uint64_t before=written-consumed;
  if(before+frames>2880) sleepus((before+frames-2880)*1000/48);
  written+=frames; calls++;
  now=nowus(); last_queue=(double)written-(double)((now-base_us)*48/1000);
  return frames;
}
int sound_driver_deinit(void){ fprintf(stderr,"MOCK: calls=%u early=%u underruns=%u remaining=%.0f\n",calls,early_calls,underflow,last_queue);return 0;}
