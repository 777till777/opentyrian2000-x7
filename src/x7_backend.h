/* X7 Game native backend for OpenTyrian2000. GPL-2.0-or-later. */
#ifndef TYRIAN_X7_BACKEND_H
#define TYRIAN_X7_BACKEND_H
#include <SDL.h>
#include <stdint.h>
#include <stdbool.h>
int x7_video_open(void);
void x7_video_close(void);
int x7_present(const uint8_t *pixels, int pitch, const uint32_t *palette, bool aspect43);
/* Profiling used by the in-game diagnostic overlay; no sampling by default. */
void x7_profile_enable(bool enabled, int speed);
void x7_profile_frame(Uint64 wait_ticks);
void x7_profile_text(char *line1, size_t n1, char *line2, size_t n2);
void x7_pad_pump(void);
void x7_pad_close(void);
/* Modal virtual keyboard. The caller owns a NUL-terminated buffer of
 * max_chars + 1 bytes. Cancel leaves it unchanged. */
bool x7_osk_edit(char *text, size_t max_chars);
bool x7_osk_keys(Uint8 selected[SDL_NUM_SCANCODES]);
bool x7_controls_help(void);
/* Dedicated virtual-keyboard controller event, not the game's Tab. */
#define X7_OSK_SCANCODE SDL_SCANCODE_F13
int x7_audio_open(SDL_AudioCallback callback, void *userdata);
int x7_audio_start(void);
void x7_audio_close(void);
void x7_audio_lock(void);
void x7_audio_unlock(void);
int x7_backend_selftest(void);
#endif
