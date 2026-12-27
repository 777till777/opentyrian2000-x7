/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "x7_backend.h"
#include <string.h>
static void silent(void *unused, Uint8 *data, int size){(void)unused; memset(data,0,size);}
int main(int argc,char **argv){(void)argc;(void)argv; if(SDL_Init(SDL_INIT_TIMER))return 1;if(x7_audio_open(silent,NULL)||x7_audio_start())return 2;SDL_Delay(6000);x7_audio_close();SDL_Quit();return 0;}
