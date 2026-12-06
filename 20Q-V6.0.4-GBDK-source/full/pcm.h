#ifndef PCM_H
#define PCM_H
#include <stdint.h>
enum {PCM_OFF,PCM_ADAPT};
extern uint8_t pcm_mode;
void pcm_start(void) BANKED;
void pcm_toggle(uint8_t right) BANKED;
enum {SFX_MOVE,SFX_SELECT,SFX_WIN,SFX_LOSE};
void sfx_play(uint8_t id) BANKED;
#endif
