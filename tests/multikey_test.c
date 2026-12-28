/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Hardware-independent test of actual keyboard events and the X7 joy_key ABI.
 * No game assets. Unrelated video/mouse functions are stubbed. */
#define _POSIX_C_SOURCE 200809L
#include "keyboard.h"
#include "x7_backend.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>

MouseSettings mouseSettings;
bool mouseInactive;
void video_on_win_resize(void) {}
void toggle_fullscreen(void) {}
void mapWindowPointToScreen(Sint32 *x,Sint32 *y) {(void)x;(void)y;}
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#e); exit(1); } } while (0)
#define B(n) (UINT32_C(1) << (n))
#define UP B(4)
#define RIGHT B(5)
#define FIRE B(13)
#define CANCEL B(12)
static volatile uint32_t *pad;
static int id=-1;
static char path[]="/tmp/x7-multikey-test-XXXXXX";
static void cleanup(void)
{
    x7_pad_close();
    x7_video_close();
    if (pad) shmdt((const void *)pad);
    if (id>=0) shmctl(id,IPC_RMID,0);
    unlink(path);
}
static void pump(uint32_t mask)
{
    *pad=mask;
    /* service_SDL_events intentionally processes one key edge per call. */
    do { service_SDL_events(true); } while (SDL_HasEvents(SDL_KEYDOWN,SDL_KEYUP));
}
static void event(SDL_Scancode sc, bool is_down)
{
    SDL_Event e; SDL_zero(e);
    e.type=is_down?SDL_KEYDOWN:SDL_KEYUP;
    e.key.keysym.scancode=sc;
    CHECK(SDL_PushEvent(&e)==1);
    do { service_SDL_events(true); } while (SDL_HasEvents(SDL_KEYDOWN,SDL_KEYUP));
}
static int modal_cancel(void *p)
{
    (void)p;
    SDL_Delay(150);
    *pad=UP|FIRE|CANCEL;
    return 0;
}
int main(void)
{
    CHECK(SDL_Init(SDL_INIT_EVENTS|SDL_INIT_TIMER)==0);
    int fd=mkstemp(path); CHECK(fd>=0); close(fd);
    key_t k=ftok(path,'a'); CHECK(k!=(key_t)-1);
    id=shmget(k,4,IPC_CREAT|IPC_EXCL|0600); CHECK(id>=0);
    void *ptr=shmat(id,NULL,0); CHECK(ptr!=(void *)-1); pad=ptr;
    CHECK(atexit(cleanup)==0);
    CHECK(setenv("X7_JOY_KEY",path,1)==0);
    init_keyboard();
    pump(UP|FIRE|RIGHT);
    CHECK(keydown && keysactive[SDL_SCANCODE_UP] && keysactive[SDL_SCANCODE_RIGHT] && keysactive[SDL_SCANCODE_SPACE]);
    pump(UP|FIRE);
    CHECK(keydown && keysactive[SDL_SCANCODE_UP] && !keysactive[SDL_SCANCODE_RIGHT] && keysactive[SDL_SCANCODE_SPACE]);
    pump(FIRE);
    CHECK(keydown && !keysactive[SDL_SCANCODE_UP] && keysactive[SDL_SCANCODE_SPACE]);
    pump(0);
    CHECK(!keydown && !keysactive[SDL_SCANCODE_SPACE]);
    // Reverse release order.
    pump(UP|FIRE);
    pump(UP);
    CHECK(keydown && keysactive[SDL_SCANCODE_UP] && !keysactive[SDL_SCANCODE_SPACE]);
    pump(0);
    CHECK(!keydown);
    // Repeat and stray keyups must not skew held-key count.
    event(SDL_SCANCODE_A,true); event(SDL_SCANCODE_A,true);
    event(SDL_SCANCODE_B,true); event(SDL_SCANCODE_C,false);
    CHECK(keydown && keysactive[SDL_SCANCODE_A] && keysactive[SDL_SCANCODE_B]);
    event(SDL_SCANCODE_A,false); event(SDL_SCANCODE_A,false);
    CHECK(keydown && keysactive[SDL_SCANCODE_B]);
    event(SDL_SCANCODE_B,false); CHECK(!keydown);
    // Engine may consume a one-shot game action without releasing the button.
    event(SDL_SCANCODE_F10,true); event(SDL_SCANCODE_F11,true);
    keysactive[SDL_SCANCODE_F10]=false;
    event(SDL_SCANCODE_F11,false); CHECK(keydown && !keysactive[SDL_SCANCODE_F10]);
    event(SDL_SCANCODE_F10,false); CHECK(!keydown);
    // One-shot virtual state does not become a fictitious physical held key.
    keysactive[SDL_SCANCODE_F12]=true;
    event(SDL_SCANCODE_A,true); event(SDL_SCANCODE_A,false);
    CHECK(!keydown && keysactive[SDL_SCANCODE_F12]);

    // Real modal resets all previously processed keys, suppresses held inputs
    // until release, and accepts fresh presses immediately afterwards.
    CHECK(x7_video_open()==0);
    static uint8_t pixels[320*200]; static uint32_t palette[256];
    CHECK(x7_present(pixels,320,palette,true)==0);
    pump(UP|FIRE);
    CHECK(keydown);
    char name[8]="ABC";
    SDL_Thread *thread=SDL_CreateThread(modal_cancel,"cancel",NULL); CHECK(thread);
    CHECK(!x7_keyboard_text(name,7));
    SDL_WaitThread(thread,NULL);
    CHECK(!keydown && !newkey && !new_text);
    for (int i=0;i<SDL_NUM_SCANCODES;++i) CHECK(!keysactive[i]);
    pump(UP|FIRE|CANCEL);
    CHECK(!keydown);
    pump(0);
    CHECK(!keydown);
    pump(FIRE);
    CHECK(keydown && keysactive[SDL_SCANCODE_SPACE]);
    pump(0);
    CHECK(!keydown && !keysactive[SDL_SCANCODE_SPACE]);
    puts("PASS: multi-key release in both orders, duplicates, engine-consumed keys, transient chord isolation, modal reset and repress.");
    return 0;
}
