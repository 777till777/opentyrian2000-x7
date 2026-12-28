/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Exercise real config load/save and JE_showVGA with deterministic pixels. */
#define _POSIX_C_SOURCE 200809L
#include "config.h"
#include "palette.h"
#include "video.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
extern bool load_opentyrian_config(void);
extern bool save_opentyrian_config(void);
int main(void)
{
    const char *dir=getenv("X7_SAVE_DIR");
    assert(dir);
    char path[512];
    snprintf(path,sizeof path,"%s/opentyrian.cfg",dir);
    static const char *names[]={"Center","Integer","Fit 8:5","Fit 4:3"};
    for (int i=0;i<4;++i) {
        FILE *f=fopen(path,"w"); assert(f);
        fprintf(f,"section video\n\titem scaling_mode \"%s\"\n",names[i]);
        fclose(f);
        assert(load_opentyrian_config());
        assert(scaling_mode==(i==2?SCALE_ASPECT_8_5:SCALE_ASPECT_4_3));
        assert(x7_aspect_index(scaling_mode)==(i==2?0:1));
        assert(!strcmp(x7_aspect_label(scaling_mode),i==2?"8:5":"4:3"));
        assert(x7_aspect_mode(x7_aspect_index(scaling_mode))==scaling_mode);
        assert(save_opentyrian_config());
        const char *saved;
        assert(config_get_string_option(config_find_section(&opentyrian_config,"video",NULL),"scaling_mode",&saved));
        assert(!strcmp(saved,i==2?"Fit 8:5":"Fit 4:3"));
        config_deinit(&opentyrian_config);
        config_init(&opentyrian_config);
        assert(load_opentyrian_config());
        assert(scaling_mode==(i==2?SCALE_ASPECT_8_5:SCALE_ASPECT_4_3));
        config_deinit(&opentyrian_config);
        config_init(&opentyrian_config);
    }
    assert(!set_scaling_mode_by_name("invalid"));
    assert(!SDL_Init(SDL_INIT_TIMER));
    init_video();
    for (int i=0;i<256;++i) rgb_palette[i]=i*257u+13;
    for (int y=0;y<200;++y) for (int x=0;x<320;++x)
        ((Uint8*)VGAScreen->pixels)[y*VGAScreen->pitch+x]=(x*17+y*31)&255;
    for (size_t i=0;i<2;++i) {
        scaling_mode=x7_aspect_mode(i);
        assert(!setenv("TEST_EXPECT_HEIGHT",i==0?"200":"240",1));
        JE_showVGA();
    }
    deinit_video(); SDL_Quit(); unlink(path);
    puts("PASS: four legacy config names, canonical save/reload, two picker indices and exact JE_showVGA RGB565 frames.");
    return 0;
}
