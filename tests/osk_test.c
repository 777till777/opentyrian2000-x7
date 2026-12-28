/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Hardware-independent MIPS test: real modal, actual SysV joy_key ABI,
 * synthetic framebuffer driver, no original game assets. */
#define _POSIX_C_SOURCE 200809L
#include "x7_backend.h"
#include "keyboard.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/shm.h>
#include <sys/ipc.h>
#define B(n) (UINT32_C(1)<<(n))
#define UP B(4)
#define RIGHT B(5)
#define DOWN B(6)
#define LEFT B(7)
#define X B(12)
#define A B(13)
#define B_ENTER B(14)
#define CANCEL X
#define Y B(15)
#define SELECT B(0)
#define L B(10)
#define R B(11)
#define START B(3)
static volatile uint32_t *pad;
static int id=-1;
static char path[]="/tmp/x7-osk-test-XXXXXX";
static void cleanup(void) {
    x7_pad_close(); x7_video_close();
    if(pad) shmdt((const void *)pad);
    if(id>=0) shmctl(id,IPC_RMID,0);
    unlink(path);
}
#define CHECK(e) do { if(!(e)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#e);exit(1);} } while(0)
static void tap(uint32_t mask) {*pad=mask;SDL_Delay(65);*pad=0;SDL_Delay(65);}
static const char grid[]="1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM.,'";
static void move_to(int *cursor,int next,int cols,int rows) {
    while(*cursor/cols!=next/cols){tap(DOWN);*cursor=(*cursor+cols)%(cols*rows);}
    while(*cursor%cols!=next%cols){tap(RIGHT);*cursor=*cursor/cols*cols+(*cursor%cols+1)%cols;}
}
static void type(int *cursor,char c){
    if(c==' '){tap(B_ENTER);return;}
    const char *p=strchr(grid,c);CHECK(p);
    move_to(cursor,(int)(p-grid),10,4);tap(A);
}
static int edit_task(void *context) {
    const int mode=*(int*)context;SDL_Delay(100);*pad=0;SDL_Delay(80);int cursor=0;
    if(mode==0) {tap(R); for(const char *p="PLAYER";*p;p++) type(&cursor,*p); tap(B_ENTER);type(&cursor,'1'); tap(L);}
    if(mode==1) {tap(R);type(&cursor,'Z');tap(CANCEL);return 0;}
    if(mode==4) {tap(R);type(&cursor,'Z');tap(SELECT);return 0;}
    if(mode==2) {for(int i=0;i<20;i++) tap(B_ENTER);}
    if(mode==3) {for(const char *p="WEIRD";*p;p++) type(&cursor,*p);}
    /* Hold Start after acceptance to assert it is not leaked into game. */
    *pad=START;return 0;
}
static void text_case(int mode,char *s,size_t limit,const char *expected,bool accept) {
    *pad=SELECT;x7_pad_pump();SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
    keysactive[X7_OSK_SCANCODE]=1;keydown=newkey=true;
    SDL_Thread *t=SDL_CreateThread(edit_task,"pad-script",&mode);CHECK(t);
    bool actual=x7_keyboard_text(s,limit);
    SDL_WaitThread(t,NULL);
    CHECK(actual==accept);CHECK(strcmp(s,expected)==0);
    CHECK(!keydown && !newkey && !keysactive[X7_OSK_SCANCODE]);
    // held close input and release must produce no events
    SDL_Event ev;x7_pad_pump();CHECK(!(SDL_PeepEvents(&ev,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1));*pad=0;x7_pad_pump();CHECK(!(SDL_PeepEvents(&ev,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1));
    // normal input must resume
    *pad=B_ENTER;x7_pad_pump();CHECK((SDL_PeepEvents(&ev,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1)&&ev.type==SDL_KEYDOWN&&ev.key.keysym.scancode==SDL_SCANCODE_RETURN);
    *pad=0;x7_pad_pump();CHECK((SDL_PeepEvents(&ev,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1)&&ev.type==SDL_KEYUP&&ev.key.keysym.scancode==SDL_SCANCODE_RETURN);
    *pad=A;x7_pad_pump();CHECK((SDL_PeepEvents(&ev,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1)&&ev.type==SDL_KEYDOWN&&ev.key.keysym.scancode==SDL_SCANCODE_SPACE);
    *pad=0;x7_pad_pump();CHECK((SDL_PeepEvents(&ev,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1)&&ev.type==SDL_KEYUP&&ev.key.keysym.scancode==SDL_SCANCODE_SPACE);
}
static int combo_task(void *context) {
    (void)context;SDL_Delay(100);*pad=0;SDL_Delay(80);int cursor=0;
    move_to(&cursor,1,6,6);tap(A);move_to(&cursor,2,6,6);tap(A);move_to(&cursor,5,6,6);tap(A);tap(Y);
    *pad=START;return 0;
}
int main(void) {
    CHECK(!SDL_Init(SDL_INIT_EVENTS|SDL_INIT_TIMER));
    int fd=mkstemp(path);CHECK(fd>=0);close(fd);atexit(cleanup);
    CHECK(!setenv("X7_JOY_KEY",path,1));
    id=shmget(ftok(path,'a'),4,IPC_CREAT|IPC_EXCL|0600);CHECK(id>=0);
    void *p=shmat(id,NULL,0);CHECK(p!=(void*)-1);pad=p;*pad=0;
    static Uint8 pix[320*200];uint32_t pal[256]={0};
    CHECK(!x7_video_open());CHECK(x7_present(pix,320,pal,true)>=0);x7_pad_pump();
    char s[32]="OLD";
    text_case(0,s,14,"PLAYER ",true); // space is retained
    strcpy(s,"OLD");text_case(1,s,14,"OLD",false);
    strcpy(s,"AB");text_case(2,s,4,"AB  ",true);
    s[0]=0;text_case(3,s,31,"WEIRD",true);
    strcpy(s,"OLD");text_case(4,s,14,"OLD",false);
    // Each physical input generates only its own down/up pair, even if held.
    SDL_Event binding;
    const uint32_t masks[] = {Y, SELECT, CANCEL, B_ENTER};
    const SDL_Scancode scans[] = {SDL_SCANCODE_TAB, X7_OSK_SCANCODE, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_RETURN};
    for (int i=0;i<4;i++) {
        *pad=masks[i];x7_pad_pump();
        CHECK(SDL_PeepEvents(&binding,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1);
        CHECK(binding.type==SDL_KEYDOWN && binding.key.keysym.scancode==scans[i]);
        SDL_Delay(850);x7_pad_pump();
        CHECK(SDL_PeepEvents(&binding,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==0);
        *pad=0;x7_pad_pump();
        CHECK(SDL_PeepEvents(&binding,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1);
        CHECK(binding.type==SDL_KEYUP && binding.key.keysym.scancode==scans[i]);
    }
    // SELECT is allowed to enter and close the modal; it never produces Tab or Escape.
    *pad=SELECT;x7_pad_pump();SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
    SDL_Thread *t=SDL_CreateThread(combo_task,"combo-script",NULL);CHECK(t);
    CHECK(x7_keyboard_game_combo());SDL_WaitThread(t,NULL);
    for(int i=0;i<SDL_NUM_SCANCODES;i++)
        CHECK(keysactive[i]==(i==SDL_SCANCODE_F2||i==SDL_SCANCODE_F3||i==SDL_SCANCODE_F6||i==SDL_SCANCODE_TAB));
    *pad=0;x7_pad_pump();SDL_Event ev;CHECK(!(SDL_PeepEvents(&ev,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1));
    puts("PASS: names, cancellation, length, title code, independent SELECT, Tab, swapped X/B, key chord, and input isolation.");
    return 0;
}
