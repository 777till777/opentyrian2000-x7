/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Exercise actual options dispatcher and in-mission options with SysV pad.
 * No original assets or sound, temporary shared memory, mock video driver. */
#define _POSIX_C_SOURCE 200809L
#include "../src/game_menu.c"
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#ifdef TEST_UK
#include "x7_localization.h"
#endif
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
#define BTN(n) (UINT32_C(1)<<(n))
static volatile uint32_t *pad;
static int id=-1;
static char path[]="/tmp/x7-controls-test-XXXXXX";
static void cleanup(void){x7_pad_close();x7_video_close();if(pad)shmdt((const void*)pad);if(id>=0)shmctl(id,IPC_RMID,0);unlink(path);}
static void tap(uint32_t b){*pad=b;SDL_Delay(80);*pad=0;SDL_Delay(90);}
static int script(void *arg){
    int mode=*(int*)arg;
    SDL_Delay(150); *pad=0; SDL_Delay(100);
    if(mode==1){for(int i=0;i<4;i++)tap(BTN(6));tap(BTN(14));}
    /* Open on the first page, visit both other pages, wrap in both directions. */
    tap(BTN(5));tap(BTN(5));tap(BTN(5));tap(BTN(7));
    if(mode==0){*pad=BTN(12);return 0;}
    tap(BTN(12));SDL_Delay(120);
    if(mode==1){tap(BTN(6));tap(BTN(14));} /* Return to game; not Quit. */
    return 0;
}
int main(int argc,char **argv){
    (void)argv;
#ifdef TEST_UK
    x7_lang_uk=true;
#endif
    CHECK(SDL_Init(SDL_INIT_EVENTS|SDL_INIT_TIMER)==0);
    int fd=mkstemp(path);CHECK(fd>=0);close(fd);atexit(cleanup);
    CHECK(setenv("X7_JOY_KEY",path,1)==0);
    id=shmget(ftok(path,'a'),4,IPC_CREAT|IPC_EXCL|0600);CHECK(id>=0);
    void *p=shmat(id,NULL,0);CHECK(p!=(void*)-1);pad=p;*pad=0;
    init_video(); init_keyboard(); audio_disabled=true; has_mouse=false;
    scaling_mode=x7_aspect_mode(argc>1?1:0);
    JE_showVGA();x7_pad_pump();
    memcpy(menuChoices,menuChoicesDefault,sizeof menuChoices);
    CHECK(menuChoices[MENU_OPTIONS]==7&&menuChoices[MENU_LIMITED_OPTIONS]==5);
    CHECK(x7_option_source_row(MENU_OPTIONS,7)==9);
    CHECK(x7_option_source_row(MENU_LIMITED_OPTIONS,3)==4&&x7_option_source_row(MENU_LIMITED_OPTIONS,4)==5&&x7_option_source_row(MENU_LIMITED_OPTIONS,5)==6);
    CHECK(x7_option_controls_row(MENU_OPTIONS,6)&&x7_option_controls_row(MENU_LIMITED_OPTIONS,2));
    CHECK(!x7_option_controls_row(MENU_OPTIONS,7)&&!x7_option_controls_row(MENU_LIMITED_OPTIONS,3));
    CHECK(x7_option_music_y(MENU_OPTIONS)==70&&x7_option_effects_y(MENU_OPTIONS)==86&&x7_option_music_y(MENU_LIMITED_OPTIONS)==54&&x7_option_effects_y(MENU_LIMITED_OPTIONS)==70);
    /* Existing save/load dispatch and back still work. */
    curMenu=MENU_OPTIONS;curSel[curMenu]=2;JE_menuFunction(2);CHECK(curMenu==MENU_LOAD_SAVE&&!performSave);
    curMenu=MENU_OPTIONS;curSel[curMenu]=3;JE_menuFunction(3);CHECK(curMenu==MENU_LOAD_SAVE&&performSave);
    curMenu=MENU_OPTIONS;curSel[curMenu]=7;JE_menuFunction(7);CHECK(curMenu==MENU_FULL_GAME);
    curMenu=MENU_LIMITED_OPTIONS;curSel[curMenu]=5;JE_menuFunction(5);CHECK(curMenu==MENU_1_PLAYER_ARCADE);
    /* Physical B opens help, then X stays inside the parent menu. */
    curMenu=MENU_OPTIONS;curSel[curMenu]=6; *pad=BTN(14);x7_pad_pump();service_SDL_events(false);CHECK(keydown);
    int mode=0;SDL_Thread *t=SDL_CreateThread(script,"guide",&mode);CHECK(t);
    JE_menuFunction(6);SDL_WaitThread(t,NULL);CHECK(curMenu==MENU_OPTIONS&&curSel[curMenu]==6);CHECK(!keydown&&!newkey);
    x7_pad_pump();service_SDL_events(false);CHECK(!newkey&&!keydown);*pad=0;x7_pad_pump();service_SDL_events(false);CHECK(!newkey&&!keydown);
    /* Normal input restored; no stale confirm/back from modal. */
    *pad=BTN(14);x7_pad_pump();service_SDL_events(false);CHECK(newkey&&keydown&&lastkey_scan==SDL_SCANCODE_RETURN);*pad=0;for(int i=0;i<10;i++){SDL_Delay(5);service_SDL_events(true);}CHECK(!keydown);
    /* Limited menu points to the same guide, stays in limited options. */
    curMenu=MENU_LIMITED_OPTIONS;curSel[curMenu]=2;mode=0;t=SDL_CreateThread(script,"limited",&mode);CHECK(t);JE_menuFunction(2);SDL_WaitThread(t,NULL);CHECK(curMenu==MENU_LIMITED_OPTIONS);*pad=0;x7_pad_pump();service_SDL_events(false);
    /* Full mission menu event loop, synthetic blank fonts/background. */
    static Uint8 dummy;shopSpriteSheet.data=&dummy;shopSpriteSheet.size=1;
    tyrMusicVolume=120;fxVolume=132;processorType=3;gameSpeed=3;mode=1;
    t=SDL_CreateThread(script,"mission",&mode);CHECK(t);CHECK(!JE_inGameSetup());SDL_WaitThread(t,NULL);
    CHECK(tyrMusicVolume==120&&fxVolume==132&&processorType==3&&gameSpeed==3);
    shopSpriteSheet.data=NULL;deinit_video();SDL_Quit();
    puts("PASS: compact menu rows, save/load/back, both options paths, all guide pages, modal input isolation and mission return.");return 0;
}
