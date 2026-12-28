/* Modified for the X7 Game native port, 2026-12-27. See X7-PORT-NOTES.md. */
/*
 * OpenTyrian: A modern cross-platform port of Tyrian
 * Copyright (C) 2007-2009  The OpenTyrian Development Team
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */
#include "video.h"
#include "keyboard.h"
#include "opentyr.h"
#include "palette.h"
#include "video_scale.h"
#include "x7_backend.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

const char *const scaling_mode_names[ScalingMode_MAX] = {"Center", "Integer", "Fit 8:5", "Fit 4:3"};
int fullscreen_display = 0;
ScalingMode scaling_mode = SCALE_ASPECT_4_3;
SDL_Surface *VGAScreen, *VGAScreenSeg, *VGAScreen2, *game_screen;
SDL_Window *main_window = NULL;
SDL_PixelFormat *main_window_tex_format = NULL;

void init_video(void)
{
    if (SDL_WasInit(SDL_INIT_VIDEO)) return;
    SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0 || x7_video_open() < 0) {
        fprintf(stderr, "X7 video init failed: %s\n", SDL_GetError()); exit(EXIT_FAILURE);
    }
    VGAScreen = VGAScreenSeg = SDL_CreateRGBSurface(0,320,200,8,0,0,0,0);
    VGAScreen2 = SDL_CreateRGBSurface(0,320,200,8,0,0,0,0);
    game_screen = SDL_CreateRGBSurface(0,320,200,8,0,0,0,0);
    main_window_tex_format = SDL_AllocFormat(SDL_PIXELFORMAT_RGB565);
    if (!VGAScreen || !VGAScreen2 || !game_screen || !main_window_tex_format) {
        fprintf(stderr, "X7 could not allocate VGA buffers\n"); exit(EXIT_FAILURE);
    }
    SDL_FillRect(VGAScreen, NULL, 0);
    scaler=0; fullscreen_display=0;
    windowHasFocus=true;
}
void deinit_video(void)
{
    x7_pad_close();
    x7_video_close();
    if (VGAScreenSeg) SDL_FreeSurface(VGAScreenSeg);
    if (VGAScreen2) SDL_FreeSurface(VGAScreen2);
    if (game_screen) SDL_FreeSurface(game_screen);
    if (main_window_tex_format) SDL_FreeFormat(main_window_tex_format);
    VGAScreen=VGAScreenSeg=VGAScreen2=game_screen=NULL;
    main_window_tex_format=NULL;
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}
void reinit_fullscreen(int value) { (void)value; fullscreen_display=0; }
void video_on_win_resize(void) {}
void toggle_fullscreen(void) {}
bool init_scaler(unsigned int value) { (void)value; scaler=0; return true; }
bool set_scaling_mode_by_name(const char *name)
{
    for (int i=0;i<ScalingMode_MAX;++i) if (!strcmp(name,scaling_mode_names[i])) {
        /* Legacy Center/Integer had the same output as 4:3. */
        scaling_mode=(i==SCALE_ASPECT_8_5)?SCALE_ASPECT_8_5:SCALE_ASPECT_4_3; return true;
    }
    return false;
}
unsigned x7_aspect_index(ScalingMode mode) { return mode==SCALE_ASPECT_8_5?0:1; }
ScalingMode x7_aspect_mode(size_t index) { return index==0?SCALE_ASPECT_8_5:SCALE_ASPECT_4_3; }
const char *x7_aspect_label(ScalingMode mode) { return x7_aspect_index(mode)==0?"8:5":"4:3"; }
void JE_clr256(SDL_Surface *screen) { SDL_FillRect(screen,NULL,0); }
void JE_showVGA(void)
{
    if (VGAScreen) x7_present(VGAScreen->pixels, VGAScreen->pitch, rgb_palette, scaling_mode!=SCALE_ASPECT_8_5);
}
/* No pointer devices are exposed by the handheld adapter. Keep these API
 * functions for the game logic; keyboard events are mapped in x7_backend. */
void mapScreenPointToWindow(Sint32 *x,Sint32 *y) { (void)x;(void)y; }
void mapWindowPointToScreen(Sint32 *x,Sint32 *y) { (void)x;(void)y; }
void scaleWindowDistanceToScreen(Sint32 *x,Sint32 *y) { (void)x;(void)y; }
