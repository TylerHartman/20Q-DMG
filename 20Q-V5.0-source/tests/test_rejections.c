/* Native headless checks for the exact engine compiled into the EXE. */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "game.c"
#undef printf
#undef putchar
uint8_t ram_bank,BGP_REG;
_Alignas(16) uint8_t ram[4][8192];
uint8_t random_byte(void){return 73;}
void cls(void){} void gotoxy(uint8_t x,uint8_t y){(void)x;(void)y;}
int pc_putchar(int ch){return ch;} int pc_printf(const char*f,...){(void)f;return 0;}
uint8_t joypad(void){return J_B;} void vsync(void){}
uint8_t pc_wait_input(void){return J_B;}
void pc_hit(int x,int y,int w,uint8_t key,int choice){(void)x;(void)y;(void)w;(void)key;(void)choice;}
void pc_wheel(uint8_t up,uint8_t down){(void)up;(void)down;}
int pc_choice(void){return -1;}
void pc_text_mode(int enabled){(void)enabled;}
int pc_take_char(void){return -1;}
int pc_escape(void){return 0;}
void set_bkg_data(uint8_t s,uint8_t n,const uint8_t*d){(void)s;(void)n;(void)d;}
void set_bkg_tiles(uint8_t x,uint8_t y,uint8_t w,uint8_t h,const uint8_t*d){(void)x;(void)y;(void)w;(void)h;(void)d;}
void save_stats(void){}

static void start_test(void){newgame();category=0;has_category=1;turn=1;SWITCH_RAM(0);category_score(category,scores,bonuses);refresh();}
static int excluded(uint16_t id){SWITCH_RAM(1);return !!is_rejected(id);}
static void assert_absent(uint16_t id){assert(excluded(id));for(uint16_t i=0;i<ranked;i++)assert(at(i)!=id);for(int i=0;i<active;i++)assert(group[i]!=id);}
int main(void){
  for(int action=WRONG;action<=CLOSE;action++){
    start_test();while(phase==ASK)step(0,0);assert(phase==GUESS);uint16_t id=at(0);uint16_t prev=ranked;int16_t score=scores[id];
    step(action,0);assert_absent(id);assert(ranked==prev-1&&scores[id]==score);assert(phase==ASK);
    back();assert(!excluded(id)&&ranked==prev&&at(0)==id&&phase==GUESS);
    forward();assert_absent(id);assert(phase==ASK);
    step(1,0);while(phase==ASK)step(1,0);assert(phase==GUESS);assert_absent(id);assert(at(0)!=id);
    uint16_t next=at(0);step(CLOSE,0);assert_absent(id);assert_absent(next);assert(ranked==prev-2);
    back();assert(!excluded(next));assert_absent(id);forward();assert_absent(next);
    newgame();assert(!excluded(id)&&!excluded(next)&&ranked==N);
  }
  start_test();while(phase==ASK)step(1,0);uint16_t id=at(0);step(RIGHT,0);assert(phase==WON&&!excluded(id));
  unsigned guesses=0;for(unsigned t=0;t<N;t+=13){start_test();uint8_t seen[N]={0};while(phase<WON){assert(pos<56);if(phase==GUESS){uint16_t id=at(0);assert(!seen[id]);seen[id]=1;step(id==t?RIGHT:((turn&1)?CLOSE:WRONG),0);guesses++;}else step(demo_response(t),0);}}
  printf("PASS: Wrong and Close exclusion, score preservation, undo/redo, subsequent guesses, new round reset, Right, and %u unique guess events across simulated rounds.\n",guesses);return 0;
}
