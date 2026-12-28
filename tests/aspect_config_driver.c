/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
static int frames;
int video_drivers_init(void){return 1;}
int video_driver_disp_frame(void *data,int w,int h,int pitch)
{
    int expected=atoi(getenv("TEST_EXPECT_HEIGHT"));
    assert(w==320 && h==expected && pitch==640);
    const uint16_t *p=data;
    for(int y=0;y<h;++y) for(int x=0;x<w;++x){
        unsigned sy=h==240?y*5/6:y;
        unsigned index=(x*17+sy*31)&255;
        assert(p[y*w+x]==(uint16_t)(index*257u+13));
    }
    ++frames;
    return 0;
}
void video_driver_deinit(void){assert(frames==2);}
int sound_driver_init(void *p,int r,int c){(void)p;(void)r;(void)c;return 0;}
int sound_driver_playframe(const void *p,int n){(void)p;return n;}
int sound_driver_deinit(void){return 0;}
