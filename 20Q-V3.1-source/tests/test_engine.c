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
static void verify_rank(void){for(uint16_t i=1;i<ranked;i++){uint16_t a=at(i-1),b=at(i);assert(scores[a]>=scores[b]);if(scores[a]==scores[b])assert(a<b);}}
static void verify_split(void){if(phase!=ASK||!pos)return;Split s=shortlist[0];int best=-32768,choice=-1;for(int q=0;q<Q;q++){if(asked[q>>3]&(1<<(q&7)))continue;int y=0,n=0;for(int k=0;k<active;k++){uint8_t f=flag(group[k],q);int w=(f&7)==0?0:(f&7)==1?weights[k]/2:(f&7)==2?weights[k]:weights[k]*3;if(f&8)y+=w;else n+=w;}int value=2*(y<n?y:n)-(y>n?y:n);if(value<-32766)value=-32766;if(value>32767)value=32767;if(value>best){best=value;choice=q;}}assert(s.q==choice&&s.value==best);}
static void start_test(uint8_t c){newgame();category=c;has_category=1;turn=1;SWITCH_RAM(0);category_score(c,scores,bonuses);refresh();}
int main(void){
    unsigned long long checked=0;for(int t=0;t<N;t++)for(int q=0;q<Q;q++){const uint8_t*p=ROM(64+q/10,(q%10)*1542+t/2);assert(flag(t,q)==((*p>>(4*(t%2)))&15));checked++;}
    for(int t=0;t<N+Q;t++){phrase(t);assert(buf[0]);}
    uint8_t seen[N]={0};for(int i=0;i<N;i++){int t=catalog_id(i);assert(t<N&&!seen[t]);seen[t]=1;}
    for(int c=0;c<5;c++){start_test(c);Split expected[6];opening_list(c,expected);for(int j=0;j<6;j++){assert(shortlist[j].q==expected[j].q);assert(shortlist[j].value==expected[j].value);}}
    for(int a=0;a<12;a++){start_test(4);Event e={0,a};apply(e,1);SWITCH_RAM(0);for(int t=0;t<N;t++){int f=flag(t,0),g=(f>>3)==side[a]?reward[a]*(f&7):0,d=(f>>3)==side[a]?g:-cost[a]*(f&7);assert(scores[t]==d && bonuses[t]==g);}apply(e,-1);SWITCH_RAM(0);for(int t=0;t<N;t++)assert(!scores[t]&&!bonuses[t]);}
    int wins=0,loss=0;unsigned events=0;for(int t=0;t<N;t++){
        start_test(t%5);while(phase<WON){assert(pos<42);uint8_t a=phase==GUESS?(at(0)==t?RIGHT:WRONG):demo_response(t);step(a,0);events++;
            if(t%97==0){verify_rank();verify_split();int16_t old[N];memcpy(old,scores,sizeof old);uint8_t saved=phase,oldturn=turn;uint16_t best=at(0);back();forward();assert(!memcmp(old,scores,sizeof old)&&saved==phase&&oldturn==turn&&best==at(0));}
        }if(phase==WON)wins++;else loss++;
    }
    printf("PASS: %llu matrix cells, %d strings, %d catalog entries, 5 categories, %d rounds, %u events; %d guessed / %d stumped.\n",checked,N+Q,N,N,events,wins,loss);return 0;
}
