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
#define L2 B(8)
#define R2 B(9)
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
static void hold(uint32_t mask,unsigned ms){*pad=mask;SDL_Delay(ms);*pad=0;SDL_Delay(65);}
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
    const int mode=*(int*)context;SDL_Delay(mode==10?1250:100);*pad=0;SDL_Delay(80);int cursor=0;
    if(mode==0) {hold(R,1150); for(const char *p="PLAYER";*p;p++) type(&cursor,*p); tap(B_ENTER);type(&cursor,'1'); tap(L);}
    if(mode==1) {hold(R,1150);type(&cursor,'Z');tap(CANCEL);return 0;}
    if(mode==4) {hold(R,1150);type(&cursor,'Z');tap(SELECT);return 0;}
    if(mode==2) {for(int i=0;i<20;i++) tap(B_ENTER);}
    if(mode==3) {for(const char *p="WEIRD";*p;p++) type(&cursor,*p);}
    // At first cursor is after ABC. Move left twice, insert X, delete B
    // forward, then move right to end and backspace C. Result AX.
    if(mode==5) {tap(L2);tap(L2);type(&cursor,'X');tap(Y);tap(R2);tap(L);}
    // A quick tap (and a 0.6s partial hold) never clears text.
    if(mode==6) {tap(R);hold(R,600);}
    if(mode==7) {hold(R,1150);type(&cursor,'Z');}
    // In a full field, insertion cannot exceed the limit. Deleting frees room.
    if(mode==8) {tap(L2);type(&cursor,'X');tap(Y);type(&cursor,'Z');}
    // Repeated cursor movement is clamped at start/end.
    if(mode==9) {hold(L2,800);tap(L);type(&cursor,'X');hold(R2,800);tap(Y);type(&cursor,'Z');}
    // Other input cancels an in-progress hold-to-clear.
    if(mode==11) {*pad=R;SDL_Delay(300);*pad=R|A;SDL_Delay(65);*pad=R;SDL_Delay(1000);*pad=0;SDL_Delay(65);}
    /* Hold Start after acceptance to assert it is not leaked into game. */
    *pad=START;return 0;
}
static void text_case(int mode,char *s,size_t limit,const char *expected,bool accept) {
    *pad=SELECT|(mode==10?R:0);x7_pad_pump();SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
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
    const int mode=*(int*)context;SDL_Delay(100);*pad=0;SDL_Delay(80);int cursor=0;
    if(mode==4) {tap(R2);*pad=START;return 0;}
    move_to(&cursor,1,6,6);tap(A);move_to(&cursor,2,6,6);tap(A);move_to(&cursor,5,6,6);tap(A);tap(Y);
    if(mode==1) tap(L2);
    if(mode==2) tap(R2);
    if(mode==3) {tap(L2);tap(L);}
    *pad=START;return 0;
}
int main(int argc,char **argv) {
    CHECK(!SDL_Init(SDL_INIT_EVENTS|SDL_INIT_TIMER));
    int fd=mkstemp(path);CHECK(fd>=0);close(fd);atexit(cleanup);
    CHECK(!setenv("X7_JOY_KEY",path,1));
    id=shmget(ftok(path,'a'),4,IPC_CREAT|IPC_EXCL|0600);CHECK(id>=0);
    void *p=shmat(id,NULL,0);CHECK(p!=(void*)-1);pad=p;*pad=0;
    static Uint8 pix[320*200];uint32_t pal[256]={0};
    CHECK(!x7_video_open());CHECK(x7_present(pix,320,pal,true)>=0);x7_pad_pump();
    if(argc==2 && strcmp(argv[1],"--preview-combo")==0) {
        int mode=4; *pad=SELECT;x7_pad_pump();SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
        SDL_Thread *t=SDL_CreateThread(combo_task,"combo-preview",&mode);CHECK(t);
        CHECK(x7_keyboard_game_combo());SDL_WaitThread(t,NULL);
        CHECK(keysactive[SDL_SCANCODE_F10]&&keysactive[SDL_SCANCODE_BACKSPACE]);
        return 0;
    }
    char s[32]="OLD";
    text_case(0,s,14,"PLAYER ",true); // space is retained
    strcpy(s,"OLD");text_case(1,s,14,"OLD",false);
    strcpy(s,"AB");text_case(2,s,4,"AB  ",true);
    s[0]=0;text_case(3,s,31,"WEIRD",true);
    strcpy(s,"OLD");text_case(4,s,14,"OLD",false);
    strcpy(s,"ABC");text_case(5,s,14,"AX",true);
    strcpy(s,"ABC");text_case(6,s,14,"ABC",true);
    strcpy(s,"ABC");text_case(7,s,14,"Z",true);
    strcpy(s,"ABC");text_case(8,s,3,"ABZ",true);
    strcpy(s,"ABC");text_case(9,s,14,"XABCZ",true);
    strcpy(s,"ABC");text_case(10,s,14,"ABC",true);
    strcpy(s,"ABC");text_case(11,s,14,"ABC1",true);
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
    for (int mode=0;mode<4;mode++) {
        *pad=SELECT;x7_pad_pump();SDL_FlushEvents(SDL_FIRSTEVENT,SDL_LASTEVENT);
        SDL_Thread *t=SDL_CreateThread(combo_task,"combo-script",&mode);CHECK(t);
        CHECK(x7_keyboard_game_combo());SDL_WaitThread(t,NULL);
        for(int i=0;i<SDL_NUM_SCANCODES;i++) {
            bool expected=mode==0?(i==SDL_SCANCODE_F2||i==SDL_SCANCODE_F3||i==SDL_SCANCODE_F6||i==SDL_SCANCODE_TAB)
                :mode==1?i==SDL_SCANCODE_F1
                :mode==2?(i==SDL_SCANCODE_F10||i==SDL_SCANCODE_BACKSPACE):false;
            CHECK(!!keysactive[i]==expected);
        }
        *pad=0;x7_pad_pump();SDL_Event ev;CHECK(!(SDL_PeepEvents(&ev,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYUP)==1));
    }
    puts("PASS: names, cancellation, length, title code, independent SELECT, Tab, swapped X/B, key chord, cursor insertion/deletion/limits, guarded clear, Help/FPS presets and input isolation.");
    return 0;
}
