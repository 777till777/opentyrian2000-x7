/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Synthetic sample regression; no game audio or assets. */
#include "loudness.h"
#include <SDL.h>
#include <stdio.h>
#include <stdint.h>
#define N 96000
static Sint16 sample[N];
static int16_t value(uint32_t i){return (int16_t)(1000+(i*73u)%9000u);}
int main(void){
 if(SDL_Init(SDL_INIT_TIMER))return 1;
 for(uint32_t i=0;i<N;i++)sample[i]=value(i);
 if(!init_audio())return 2;
 set_volume(255,255);
 multiSamplePlay(sample,N,0,7);
 SDL_Delay(2300);
 deinit_audio();
 SDL_Quit();
 puts("synthetic sample test ended");
 return 0;
}
