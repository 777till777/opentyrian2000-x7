/* X7 Game native backend for OpenTyrian2000. GPL-2.0-or-later.
 * Uses the documented X7/TreeFrogUI TF_DRIVER ABI and joy_key bitmask.
 */
#include "x7_backend.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>

static void *driver;
static int (*video_init)(void);
static int (*video_frame)(void *, int, int, int);
static void (*video_deinit)(void);
static int (*sound_init)(void *, int, int);
static int (*sound_frame)(const void *, int);
static int (*sound_deinit)(void);
static bool video_active;
static uint16_t frame[320 * 240];
static int frame_height;

static int driver_load(void)
{
    if (driver) return 0;
    const char *path = getenv("TF_DRIVER");
    if (!path || !*path) path = "/usr/lib/x7-tfdriver.so";
    driver = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!driver) { fprintf(stderr, "X7 driver: %s\n", dlerror()); return -1; }
#define LOAD(field, name) do { void *p = dlsym(driver, name); if (!p) goto fail; memcpy(&field, &p, sizeof(field)); } while (0)
    LOAD(video_init, "video_drivers_init");
    LOAD(video_frame, "video_driver_disp_frame");
    LOAD(video_deinit, "video_driver_deinit");
    LOAD(sound_init, "sound_driver_init");
    LOAD(sound_frame, "sound_driver_playframe");
    LOAD(sound_deinit, "sound_driver_deinit");
#undef LOAD
    return 0;
fail:
    fprintf(stderr, "X7 driver ABI: %s\n", dlerror());
    dlclose(driver); driver = NULL;
    return -1;
}
int x7_video_open(void)
{
    if (video_active) return 0;
    if (driver_load() || video_init() <= 0) return -1;
    video_active = true;
    return 0;
}
void x7_video_close(void)
{
    if (video_active) video_deinit();
    video_active = false;
    frame_height = 0;
}
/* The original VGA image is 320x200 with non-square pixels. 320x240 lets
 * X7's exact 2x scaler fill a 640x480 screen with the original 4:3 shape. */
/* Actual frame timings, reset on speed changes and when the overlay closes.
 * FPS counts completed gameplay frames, not LCD refreshes. The previous
 * interval includes game logic, UI-independent CPU work and scheduling. */
static struct {
    bool enabled;
    int speed;
    Uint64 last, wall, wait, rgb, driver, frequency, last_rgb, last_driver;
    unsigned frames;
    double fps, ms_wait, ms_rgb, ms_driver, ms_other;
    bool valid;
    char line1[48], line2[48];
} perf;

void x7_profile_enable(bool enabled, int speed)
{
    if (enabled != perf.enabled || (enabled && speed != perf.speed)) {
        memset(&perf, 0, sizeof perf);
        perf.enabled = enabled;
        perf.speed = speed;
        if (enabled) perf.frequency = SDL_GetPerformanceFrequency();
    }
}
static void x7_profile_reset_window(void)
{
    perf.wall = perf.wait = perf.rgb = perf.driver = 0;
    perf.frames = 0;
}
void x7_profile_frame(Uint64 wait_ticks)
{
    if (!perf.enabled || !perf.frequency) return;
    Uint64 now = SDL_GetPerformanceCounter(), delta = now - perf.last;
    if (perf.last && delta <= perf.frequency / 4) {
        perf.wall += delta;
        perf.wait += wait_ticks;
        perf.rgb += perf.last_rgb;
        perf.driver += perf.last_driver;
        perf.frames++;
        if (perf.wall >= perf.frequency) {
            double scale = 1000.0 / ((double)perf.frequency * perf.frames);
            perf.fps = (double)perf.frames * (double)perf.frequency / perf.wall;
            perf.ms_wait = perf.wait * scale;
            perf.ms_rgb = perf.rgb * scale;
            perf.ms_driver = perf.driver * scale;
            double total = perf.wall * scale;
            perf.ms_other = total - perf.ms_wait - perf.ms_rgb - perf.ms_driver;
            if (perf.ms_other < 0) perf.ms_other = 0;
            snprintf(perf.line1, sizeof perf.line1, "FPS %.1f  GAME %.1f MS", perf.fps, perf.ms_other);
            snprintf(perf.line2, sizeof perf.line2, "WAIT %.1f  RGB %.1f  LCD %.1f", perf.ms_wait, perf.ms_rgb, perf.ms_driver);
            perf.valid = true;
            fprintf(stderr, "x7-perf: %.1f FPS game/other %.2fms wait %.2fms rgb %.2fms driver %.2fms\n",
                    perf.fps, perf.ms_other, perf.ms_wait, perf.ms_rgb, perf.ms_driver);
            x7_profile_reset_window();
        }
    } else {
        /* An in-game menu, keyboard, long stall or new level is not a
         * representative frame; start a fresh measurement. */
        x7_profile_reset_window();
        perf.valid = false;
    }
    perf.last = now;
}
void x7_profile_text(char *line1, size_t n1, char *line2, size_t n2)
{
    if (!perf.valid) {
        SDL_strlcpy(line1, "FPS: MEASURING", n1);
        SDL_strlcpy(line2, "WAIT FOR 1 SECOND", n2);
    } else {
        SDL_strlcpy(line1, perf.line1, n1);
        SDL_strlcpy(line2, perf.line2, n2);
    }
}

int x7_present(const uint8_t *pixels, int pitch, const uint32_t *palette, bool aspect43)
{
    if (!video_active || !pixels || !palette || pitch < 320) return -1;
    const Uint64 start = perf.enabled ? SDL_GetPerformanceCounter() : 0;
    const int h = aspect43 ? 240 : 200;
    /* 4:3 correction maps yout to floor(yout*5/6). Convert each original
     * row once, then copy the repeated row within normal cached RAM. */
    uint16_t *dst = frame;
    for (int y = 0; y < 200; ++y) {
        const uint8_t *row = pixels + y * pitch;
        for (int x = 0; x < 320; x += 4) {
            dst[x]     = (uint16_t)palette[row[x]];
            dst[x + 1] = (uint16_t)palette[row[x + 1]];
            dst[x + 2] = (uint16_t)palette[row[x + 2]];
            dst[x + 3] = (uint16_t)palette[row[x + 3]];
        }
        dst += 320;
        if (aspect43 && y % 5 == 0) {
            memcpy(dst, dst - 320, 640);
            dst += 320;
        }
    }
    frame_height = h;
    if (perf.enabled) perf.last_rgb = SDL_GetPerformanceCounter() - start;
    const Uint64 before_driver = perf.enabled ? SDL_GetPerformanceCounter() : 0;
    int result = video_frame(frame, 320, h, 640);
    if (perf.enabled) perf.last_driver = SDL_GetPerformanceCounter() - before_driver;
    return result;
}

static volatile const uint32_t *pad;
static uint32_t previous;
static uint32_t next_attach, suppressed;
struct binding { uint32_t mask; SDL_Scancode scan; };
#define B(n) (UINT32_C(1) << (n))
static const struct binding mapping[] = {
    { B(4), SDL_SCANCODE_UP }, { B(6), SDL_SCANCODE_DOWN },
    { B(7), SDL_SCANCODE_LEFT }, { B(5), SDL_SCANCODE_RIGHT },
    { B(13), SDL_SCANCODE_SPACE }, { B(12), SDL_SCANCODE_ESCAPE }, { B(0), X7_OSK_SCANCODE },
    { B(14), SDL_SCANCODE_RETURN }, { B(10)|B(8), SDL_SCANCODE_LCTRL },
    { B(11)|B(9), SDL_SCANCODE_LALT }, { B(3), SDL_SCANCODE_P },
    { B(15), SDL_SCANCODE_TAB },
};
#undef B
static void push_key(SDL_Scancode scan, bool down)
{
    SDL_Event ev; SDL_zero(ev);
    ev.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    ev.key.state = down ? SDL_PRESSED : SDL_RELEASED;
    ev.key.keysym.scancode = scan;
    ev.key.keysym.sym = SDL_GetKeyFromScancode(scan);
    ev.key.keysym.mod = KMOD_NONE;
    SDL_PushEvent(&ev);
}
void x7_pad_pump(void)
{
    if (!pad) {
        uint32_t now = SDL_GetTicks();
        if ((int32_t)(now - next_attach) < 0) return;
        next_attach = now + 200;
        const char *path = getenv("X7_JOY_KEY");
        key_t k = ftok(path && *path ? path : "/tmp/joy_key", 'a');
        if (k == (key_t)-1) return;
        int id = shmget(k, 4, 0666);
        if (id < 0) return;
        void *p = shmat(id, NULL, SHM_RDONLY);
        if (p == (void *)-1) return;
        pad = p;
    }
    uint32_t raw = *pad;
    suppressed &= raw;
    uint32_t current = raw & ~suppressed;
    for (size_t i = 0; i < sizeof mapping / sizeof mapping[0]; ++i) {
        uint32_t m = mapping[i].mask;
        if (!!(previous & m) != !!(current & m))
            push_key(mapping[i].scan, !!(current & m));
    }
    previous = current;
}
void x7_pad_close(void)
{
    if (pad) shmdt((const void *)pad);
    pad = NULL; previous = 0; next_attach = 0; suppressed = 0;
}

/* Small asset-independent RGB565 keyboard. Text and key-chord modes share
 * navigation, input isolation, and the same framebuffer path as the game. */
#define PB(n) (UINT32_C(1) << (n))
#define PAD_UP PB(4)
#define PAD_RIGHT PB(5)
#define PAD_DOWN PB(6)
#define PAD_LEFT PB(7)
#define PAD_X PB(12)
#define PAD_A PB(13)
#define PAD_B PB(14)
#define PAD_SELECT PB(0)
#define PAD_Y PB(15)
#define PAD_L1 PB(10)
#define PAD_R1 PB(11)
#define PAD_L2 PB(8)
#define PAD_R2 PB(9)
#define PAD_L (PAD_L1|PAD_L2)
#define PAD_R (PAD_R1|PAD_R2)
#define PAD_START PB(3)
#define PAD_DIR (PAD_UP|PAD_RIGHT|PAD_DOWN|PAD_LEFT)
#define PAD_USED (PAD_DIR|PAD_X|PAD_A|PAD_B|PAD_SELECT|PAD_Y|PAD_L|PAD_R|PAD_START)

static uint16_t osk_image[320 * 200], osk_scaled[320 * 240];
/* 5x7 glyphs, authored for this overlay; game data is never needed. */
static const struct { char ch; uint8_t row[7]; } glyphs[] = {
 {'A',{14,17,17,31,17,17,17}}, {'B',{30,17,17,30,17,17,30}},
 {'C',{14,17,16,16,16,17,14}}, {'D',{30,17,17,17,17,17,30}},
 {'E',{31,16,16,30,16,16,31}}, {'F',{31,16,16,30,16,16,16}},
 {'G',{14,17,16,23,17,17,15}}, {'H',{17,17,17,31,17,17,17}},
 {'I',{14,4,4,4,4,4,14}}, {'J',{7,2,2,2,18,18,12}},
 {'K',{17,18,20,24,20,18,17}}, {'L',{16,16,16,16,16,16,31}},
 {'M',{17,27,21,21,17,17,17}}, {'N',{17,25,21,19,17,17,17}},
 {'O',{14,17,17,17,17,17,14}}, {'P',{30,17,17,30,16,16,16}},
 {'Q',{14,17,17,17,21,18,13}}, {'R',{30,17,17,30,20,18,17}},
 {'S',{15,16,16,14,1,1,30}}, {'T',{31,4,4,4,4,4,4}},
 {'U',{17,17,17,17,17,17,14}}, {'V',{17,17,17,17,17,10,4}},
 {'W',{17,17,17,21,21,27,17}}, {'X',{17,17,10,4,10,17,17}},
 {'Y',{17,17,10,4,4,4,4}}, {'Z',{31,1,2,4,8,16,31}},
 {'0',{14,17,19,21,25,17,14}}, {'1',{4,12,4,4,4,4,14}},
 {'2',{14,17,1,2,4,8,31}}, {'3',{30,1,1,14,1,1,30}},
 {'4',{2,6,10,18,31,2,2}}, {'5',{31,16,16,30,1,1,30}},
 {'6',{14,16,16,30,17,17,14}}, {'7',{31,1,2,4,8,8,8}},
 {'8',{14,17,17,14,17,17,14}}, {'9',{14,17,17,15,1,1,14}},
 {'-',{0,0,0,31,0,0,0}}, {'.',{0,0,0,0,0,12,12}},
 {',',{0,0,0,0,0,12,8}}, {'\'',{4,4,8,0,0,0,0}},
 {'/',{1,1,2,4,8,16,16}}, {'\\',{16,16,8,4,2,1,1}},
 {':',{0,12,12,0,12,12,0}}, {'+',{0,4,4,31,4,4,0}},
 {'!',{4,4,4,4,4,0,4}}, {'?',{14,17,1,2,4,0,4}},
 {'_',{0,0,0,0,0,0,31}}
};
static void osk_rect(int x,int y,int w,int h,uint16_t c)
{
    for(int j=y;j<y+h && j<200;j++)
        for(int i=x;i<x+w && i<320;i++)
            if(i>=0 && j>=0) osk_image[j*320+i]=c;
}
static void osk_text(int x,int y,const char *text,int scale,uint16_t c)
{
    for(;*text;text++,x+=6*scale) {
        char ch=*text;
        if(ch>='a' && ch<='z') ch=(char)(ch-'a'+'A');
        for(size_t g=0;g<sizeof glyphs/sizeof glyphs[0];g++) {
            if(glyphs[g].ch!=ch) continue;
            for(int j=0;j<7;j++) for(int i=0;i<5;i++)
                if(glyphs[g].row[j] & (16>>i))
                    osk_rect(x+i*scale,y+j*scale,scale,scale,c);
            break;
        }
    }
}
static void osk_center(int x,int y,int w,const char *s,int scale,uint16_t c)
{
    osk_text(x+(w-((int)strlen(s)*6-1)*scale)/2,y,s,scale,c);
}
static const char osk_letters[]="1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM.,'";
static const struct { const char *label; SDL_Scancode scan; } osk_buttons[]={
 {"F1",SDL_SCANCODE_F1},{"F2",SDL_SCANCODE_F2},{"F3",SDL_SCANCODE_F3},{"F4",SDL_SCANCODE_F4},{"F5",SDL_SCANCODE_F5},{"F6",SDL_SCANCODE_F6},
 {"F7",SDL_SCANCODE_F7},{"F8",SDL_SCANCODE_F8},{"F9",SDL_SCANCODE_F9},{"F10",SDL_SCANCODE_F10},{"F11",SDL_SCANCODE_F11},{"F12",SDL_SCANCODE_F12},
 {"1",SDL_SCANCODE_1},{"2",SDL_SCANCODE_2},{"3",SDL_SCANCODE_3},{"4",SDL_SCANCODE_4},{"5",SDL_SCANCODE_5},{"6",SDL_SCANCODE_6},
 {"7",SDL_SCANCODE_7},{"8",SDL_SCANCODE_8},{"9",SDL_SCANCODE_9},{"0",SDL_SCANCODE_0},{"TAB",SDL_SCANCODE_TAB},{"CAPS",SDL_SCANCODE_CAPSLOCK},
 {"BKSP",SDL_SCANCODE_BACKSPACE},{"/",SDL_SCANCODE_SLASH},{"\\",SDL_SCANCODE_BACKSLASH},{"-",SDL_SCANCODE_MINUS},{"SCROL",SDL_SCANCODE_SCROLLLOCK},{"NUM",SDL_SCANCODE_NUMLOCKCLEAR},
 {"C",SDL_SCANCODE_C},{"P",SDL_SCANCODE_P},{"ESC",SDL_SCANCODE_ESCAPE},{"CTRL",SDL_SCANCODE_LCTRL},{"ALT",SDL_SCANCODE_LALT},{"ENTER",SDL_SCANCODE_RETURN}
};
/* Keep a readable selected-key summary independent of the grid highlight.
 * The grid is authoritative even if an unusually large chord is truncated. */
static void osk_combo_summary(const Uint8 *keys, char first[49], char second[49])
{
    unsigned count=0;
    for(size_t i=0;i<sizeof osk_buttons/sizeof osk_buttons[0];i++)
        if(keys[osk_buttons[i].scan]) count++;
    snprintf(first,49,"SELECTED %u:",count);
    second[0]=0;
    if(!count) {SDL_strlcat(first," NONE",49);return;}
    char *line=first;
    bool first_key=true;
    for(size_t i=0;i<sizeof osk_buttons/sizeof osk_buttons[0];i++) {
        if(!keys[osk_buttons[i].scan]) continue;
        const char *label=osk_buttons[i].label;
        const char *separator=first_key||!line[0]?" ":" + ";
        if(strlen(line)+strlen(separator)+strlen(label)>48) {
            if(line==second) {
                if(strlen(second)>44) second[44]=0;
                SDL_strlcat(second," ...",49);
                return;
            }
            line=second;separator="";
        }
        SDL_strlcat(line,separator,49);SDL_strlcat(line,label,49);
        first_key=false;
    }
}
static void osk_draw(const char *text, size_t limit, int cursor, size_t pos,
                     unsigned clear_progress, const Uint8 *keys)
{
    const bool combo=keys!=NULL;
    const uint16_t bg=0x0843, panel=0x1948, border=0x4aef, white=0xffff,
                   accent=0x6e9f, dark=0x0863, selected=0x05d9, marked=0xfd20;
    osk_rect(0,0,320,200,bg);
    osk_rect(6,6,308,188,border); osk_rect(8,8,304,184,panel);
    osk_center(8,13,304,combo?"KEY COMBINATION":"ON-SCREEN KEYBOARD",2,white);
    if(!combo) {
        char count[16]; snprintf(count,sizeof count,"%u / %u",(unsigned)strlen(text),(unsigned)limit);
        osk_rect(16,34,288,32,bg);
        int scale=limit<=23?2:1;
        osk_text(22,38,text,scale,white);
        /* Underline the insertion position without covering its character. */
        osk_rect(22+(int)pos*6*scale,38+7*scale+1,5*scale,2,accent);
        osk_text(304-(int)strlen(count)*6,57,count,1,accent);
        if(clear_progress) {
            osk_text(22,57,"HOLD TO CLEAR",1,marked);
            osk_rect(108,58,96,5,border);
            osk_rect(109,59,(94*clear_progress)/10,3,marked);
        }
    } else {
        char line1[49],line2[49];
        osk_combo_summary(keys,line1,line2);
        osk_text(16,34,line1,1,accent);
        if(line2[0]) osk_text(16,45,line2,1,accent);
        else osk_text(16,45,"START SENDS SELECTED KEYS ONCE",1,white);
    }
    int cols=combo?6:10, rows=combo?6:4, cell_w=combo?48:29, cell_h=combo?17:21;
    int origin_x=combo?16:15, origin_y=combo?58:70;
    for(int r=0;r<rows;r++) for(int col=0;col<cols;col++) {
        int i=r*cols+col,x=origin_x+col*cell_w,y=origin_y+r*cell_h;
        const bool active=combo && keys[osk_buttons[i].scan];
        uint16_t color=i==cursor?selected:active?marked:dark;
        osk_rect(x,y,cell_w-2,cell_h-2,i==cursor?white:border);
        osk_rect(x+1,y+1,cell_w-4,cell_h-4,color);
        char letter[2]={combo?' ':osk_letters[i],0};
        const char *s=combo?osk_buttons[i].label:letter;
        int scale=combo?1:2;
        osk_center(x,y+(cell_h-2-7*scale)/2,cell_w-2,s,scale,active&&i!=cursor?bg:white);
        if(active && i==cursor) osk_rect(x+2,y+2,3,3,marked);
    }
    if(combo) {
        osk_center(8,161,304,"D-PAD MOVE  A TOGGLE  Y TAB  L1 CLEAR",1,white);
        osk_center(8,172,304,"L2 HELP PRESET  R2 FPS PRESET",1,accent);
        osk_center(8,183,304,"START SEND   X/SELECT CANCEL",1,white);
    } else {
        osk_center(8,159,304,"D-PAD MOVE  A LETTER  B SPACE",1,white);
        osk_center(8,170,304,"L2/R2 CURSOR  L1 BKSP  Y DELETE",1,white);
        osk_center(8,181,304,"HOLD R1 CLEAR  START OK  X/SELECT CANCEL",1,accent);
    }
    int h=frame_height;
    for(int y=0;y<h;y++)
        memcpy(osk_scaled+y*320,osk_image+(y*200/h)*320,640);
    video_frame(osk_scaled,320,h,640);
}
static bool osk_run(char *text,size_t limit,Uint8 *keys)
{
    if(!pad || !video_active || !frame_height) return false;
    int cols=keys?6:10, rows=keys?6:4, cursor=0;
    size_t len=text?strlen(text):0, pos=len;
    uint32_t old=*pad & PAD_USED, repeat_mask=0, repeat_at=0, clear_since=0;
    /* A shoulder held when opening the keyboard must never arm clear. */
    bool clear_armed=false;
    unsigned clear_progress=0;
    bool accepted=false, done=false, dirty=true;
    while(!done) {
        uint32_t raw=*pad & PAD_USED, pressed=raw & ~old;
        uint32_t now=SDL_GetTicks();
        uint32_t repeatable=raw & (PAD_DIR|(keys?0:(PAD_L2|PAD_R2|PAD_L1|PAD_Y)));
        if(repeatable!=repeat_mask) {repeat_mask=repeatable;repeat_at=now+320;}
        else if(repeatable && (int32_t)(now-repeat_at)>=0) {pressed|=repeatable;repeat_at=now+95;}
        old=raw;
        if(pressed & PAD_LEFT)  {cursor=cursor/cols*cols+(cursor%cols+cols-1)%cols;dirty=true;}
        if(pressed & PAD_RIGHT) {cursor=cursor/cols*cols+(cursor%cols+1)%cols;dirty=true;}
        if(pressed & PAD_UP)    {cursor=(cursor+cols*(rows-1))%(cols*rows);dirty=true;}
        if(pressed & PAD_DOWN)  {cursor=(cursor+cols)%(cols*rows);dirty=true;}
        if(pressed & (PAD_X|PAD_SELECT)) {done=true;}
        else if(pressed & PAD_START) {accepted=true;done=true;}
        else if(keys) {
            if(pressed & PAD_A) {keys[osk_buttons[cursor].scan]^=1;dirty=true;}
            if(pressed & PAD_Y) {keys[SDL_SCANCODE_TAB]^=1;dirty=true;}
            if(pressed & PAD_L1) {memset(keys,0,SDL_NUM_SCANCODES);dirty=true;}
            if(pressed & PAD_L2) {
                memset(keys,0,SDL_NUM_SCANCODES);
                keys[SDL_SCANCODE_F1]=1;dirty=true;
            }
            if(pressed & PAD_R2) {
                memset(keys,0,SDL_NUM_SCANCODES);
                keys[SDL_SCANCODE_F10]=keys[SDL_SCANCODE_BACKSPACE]=1;dirty=true;
            }
        } else {
            if((pressed & PAD_L2) && pos) {pos--;dirty=true;}
            if((pressed & PAD_R2) && pos<len) {pos++;dirty=true;}
            if((pressed & PAD_A) && len<limit) {
                memmove(text+pos+1,text+pos,len-pos+1);text[pos++]=osk_letters[cursor];len++;dirty=true;
            }
            if((pressed & PAD_B) && len<limit) {
                memmove(text+pos+1,text+pos,len-pos+1);text[pos++]=' ';len++;dirty=true;
            }
            if((pressed & PAD_L1) && pos) {
                memmove(text+pos-1,text+pos,len-pos+1);pos--;len--;dirty=true;
            }
            if((pressed & PAD_Y) && pos<len) {
                memmove(text+pos,text+pos+1,len-pos);len--;dirty=true;
            }
            if((pressed & PAD_R1) && !(pressed & ~PAD_R1) && len) {clear_armed=true;clear_since=now;clear_progress=1;dirty=true;}
            /* Release R1 early to cancel. Even holding it through another
             * edit cannot repeatedly clear subsequently typed text. */
            if(clear_armed) {
                if(!(raw & PAD_R1) || (pressed & ~PAD_R1)) {clear_armed=false;clear_progress=0;dirty=true;}
                else if(now-clear_since>=1000) {
                    text[0]=0;len=pos=0;clear_armed=false;clear_progress=0;dirty=true;
                } else {
                    unsigned progress=1+(now-clear_since)/100;
                    if(progress!=clear_progress) {clear_progress=progress;dirty=true;}
                }
            }
        }
        if(dirty && !done) {osk_draw(text,limit,cursor,pos,clear_progress,keys);dirty=false;}
        if(!done) SDL_Delay(15);
    }
    /* Consume all modal inputs, including the still-held close button, until
     * physically released. Never leak START into pause or X into game menus. */
    suppressed |= *pad & PAD_USED;
    previous=0;
    video_frame(frame,320,frame_height,640);
    return accepted;
}
bool x7_osk_edit(char *text,size_t max_chars)
{
    if(!text || !max_chars || max_chars>31) return false;
    char copy[32];
    size_t n=0;
    while(n<max_chars && text[n]) {copy[n]=text[n];n++;}
    copy[n]=0;
    if(!osk_run(copy,max_chars,NULL)) return false;
    memcpy(text,copy,strlen(copy)+1);
    return true;
}
bool x7_osk_keys(Uint8 selected[SDL_NUM_SCANCODES])
{
    Uint8 copy[SDL_NUM_SCANCODES]={0};
    if(!selected || !osk_run(NULL,0,copy)) return false;
    memcpy(selected,copy,sizeof copy);
    return true;
}
/* Read-only reference: pages share the keyboard overlay's asset-independent
 * renderer and raw controller isolation. No settings or virtual keys change. */
static void controls_help_draw(unsigned page)
{
    static const struct { const char *button, *action; } pages[3][10] = {
        { {"D-PAD","Move / navigate"}, {"A","Fire / confirm"}, {"B","Toggle rear mode / confirm"}, {"X","Options / back"}, {"L1/L2","Left sidekick"}, {"R1/R2","Right sidekick"}, {"Y","Tab"}, {"START","Pause"}, {"SELECT","Keyboard / key chords"}, {"FN","X7 system menu"} },
        { {"SELECT","Open in a name field / title"}, {"D-PAD","Move across keys"}, {"A","Insert letter"}, {"B","Insert space"}, {"L2/R2","Move text cursor"}, {"L1/Y","Delete left / right"}, {"R1","Hold 1 sec to clear"}, {"START","Accept text"}, {"X/SELECT","Cancel edit"} },
        { {"SELECT","Open during a mission"}, {"D-PAD","Move across keys"}, {"A","Toggle selected key"}, {"Y","Toggle Tab"}, {"L1","Clear selection"}, {"L2","Help preset: F1"}, {"R2","FPS preset: F10+BKSP"}, {"START","Send selected keys once"}, {"X/SELECT","Cancel without sending"} },
    };
    static const char *const titles[] = {"GAMEPLAY / MENUS","TEXT KEYBOARD","KEY CHORDS"};
    const uint16_t bg=0x0843,panel=0x1948,border=0x4aef,white=0xffff,accent=0x6e9f;
    osk_rect(0,0,320,200,bg);
    osk_rect(6,6,308,188,border); osk_rect(8,8,304,184,panel);
    osk_center(8,13,304,"X7 CONTROLS",2,white);
    char number[8]; snprintf(number,sizeof number,"%u/3",page+1);
    osk_text(278,36,number,1,accent);
    osk_text(18,36,titles[page],1,accent);
    osk_rect(18,47,284,1,border);
    for (unsigned i=0;i<10 && pages[page][i].button;i++) {
        int y=54+(int)i*12;
        osk_text(20,y,pages[page][i].button,1,accent);
        osk_text(89,y,pages[page][i].action,1,white);
    }
    osk_rect(18,176,284,1,border);
    osk_center(8,181,304,"LEFT/RIGHT PAGE   X/SELECT BACK",1,white);
    for(int y=0;y<frame_height;y++)
        memcpy(osk_scaled+y*320,osk_image+(y*200/frame_height)*320,640);
    video_frame(osk_scaled,320,frame_height,640);
}
bool x7_controls_help(void)
{
    if(!pad || !video_active || !frame_height) return false;
    unsigned page=0;
    uint32_t old=*pad & PAD_USED;
    controls_help_draw(page);
    for(;;) {
        uint32_t raw=*pad & PAD_USED, pressed=raw & ~old;
        old=raw;
        if(pressed & (PAD_X|PAD_SELECT)) break;
        if(pressed & PAD_LEFT) {page=(page+2)%3;controls_help_draw(page);}
        else if(pressed & PAD_RIGHT) {page=(page+1)%3;controls_help_draw(page);}
        SDL_Delay(15);
    }
    suppressed |= *pad & PAD_USED;
    previous=0;
    video_frame(frame,320,frame_height,640);
    return true;
}

#undef PB

/* Audio uses the native driver's blocking 48 kHz stream. The game mixer
 * generates mono samples; duplicate to stereo as expected by the ABI. */
static SDL_mutex *audio_mutex;
static SDL_Thread *audio_thread;
static SDL_atomic_t playing;
static SDL_AudioCallback mixer;
static void *mixer_data;
static bool sound_active;
static int sound_worker(void *unused)
{
    (void)unused;
    enum { FRAMES = 480 };
    int16_t mono[FRAMES], stereo[FRAMES * 2];
    /* The X7 driver uses a blocking ALSA stream with a ~60 ms buffer.
     * Let it fill that buffer and pace us from the hardware clock. A
     * per-block SDL_Delay continually loses time to scheduler jitter and
     * prevents the buffer from recovering even when the mixer is fast. */
    const bool test_stream = getenv("X7TF_PCM") != NULL;
    unsigned failures = 0;
    while (SDL_AtomicGet(&playing)) {
        SDL_LockMutex(audio_mutex);
        memset(mono, 0, sizeof mono);
        mixer(mixer_data, (Uint8 *)mono, sizeof mono);
        SDL_UnlockMutex(audio_mutex);
        for (int i = 0; i < FRAMES; ++i) stereo[2*i] = stereo[2*i+1] = mono[i];
        int sent = 0;
        while (sent < FRAMES && SDL_AtomicGet(&playing)) {
            int rc = sound_frame(stereo + sent * 2, FRAMES - sent);
            if (rc <= 0 || rc > FRAMES - sent) {
                /* Driver may already have recovered ALSA. Back off on a
                 * failed/invalid write instead of spinning or logging every block. */
                if (++failures == 1 || failures % 100 == 0)
                    fprintf(stderr, "X7 audio: driver write returned %d (failure %u)\n", rc, failures);
                SDL_Delay(10);
                break;
            }
            sent += rc;
        }
        /* Only the driver's synthetic PCM-file test is nonblocking. */
        if (test_stream) SDL_Delay(10);
    }
    return 0;
}
int x7_audio_open(SDL_AudioCallback callback, void *userdata)
{
    if (!callback || driver_load() || sound_init(NULL, 48000, 2) < 0) return -1;
    sound_active = true;
    audio_mutex = SDL_CreateMutex();
    if (!audio_mutex) { x7_audio_close(); return -1; }
    mixer=callback; mixer_data=userdata;
    return 0;
}
int x7_audio_start(void)
{
    if (!audio_mutex) return -1;
    SDL_AtomicSet(&playing, 1);
    audio_thread = SDL_CreateThread(sound_worker, "x7audio", NULL);
    if (!audio_thread) { SDL_AtomicSet(&playing, 0); x7_audio_close(); return -1; }
    return 0;
}
void x7_audio_lock(void) { if (audio_mutex) SDL_LockMutex(audio_mutex); }
void x7_audio_unlock(void) { if (audio_mutex) SDL_UnlockMutex(audio_mutex); }
void x7_audio_close(void)
{
    SDL_AtomicSet(&playing, 0);
    if (audio_thread) SDL_WaitThread(audio_thread, NULL);
    audio_thread=NULL;
    if (sound_active) sound_deinit();
    sound_active=false;
    if (audio_mutex) SDL_DestroyMutex(audio_mutex);
    audio_mutex=NULL;
}
static void silence(void *unused, Uint8 *stream, int length)
{ (void)unused; memset(stream, 0, length); }
int x7_backend_selftest(void)
{
    static uint8_t pixels[320*200];
    uint32_t pal[256] = {0};
    pal[1]=0xf800; pal[2]=0x07e0; pal[3]=0x001f;
    for (int y=0; y<200; ++y) for (int x=0; x<320; ++x)
        pixels[y*320+x] = (uint8_t)(1+x/107);
    if (x7_video_open() || x7_present(pixels, 320, pal, true) < 0) return 2;
    if (x7_audio_open(silence,NULL) || x7_audio_start()) { x7_video_close(); return 3; }
    SDL_Delay(150);
    x7_pad_pump(); x7_pad_close();
    x7_audio_close(); x7_video_close();
    puts("X7 backend smoke test passed (synthetic framebuffer, silent audio).");
    return 0;
}
