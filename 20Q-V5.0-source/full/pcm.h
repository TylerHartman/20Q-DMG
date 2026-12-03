#ifndef PCM_H
#define PCM_H
#include <stdint.h>
extern uint8_t pcm_enabled;
void pcm_start(void) BANKED;
void pcm_toggle(void) BANKED;
enum {SFX_MOVE,SFX_SELECT,SFX_WIN,SFX_LOSE};
void sfx_play(uint8_t id) BANKED;
#endif
