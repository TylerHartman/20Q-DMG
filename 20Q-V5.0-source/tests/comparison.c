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
uint8_t joypad(void){return 0;} void vsync(void){}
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

static uint8_t raw_matrix[N*Q];
static uint64_t response_counts[12];
static uint32_t hash32(uint32_t x){ x ^= x>>16; x *= UINT32_C(0x7feb352d); x ^= x>>15; x *= UINT32_C(0x846ca68b); return x^(x>>16); }
/* Pure functions of target, question and profile: both engines get identical answers to the same question. */
static uint8_t answer(uint16_t t,int profile){
    uint16_t q=shortlist[0].q; uint8_t f=raw_matrix[(size_t)t*Q+q], s=f&7, yes=!!(f&8);
    assert(flag(t,q)==(((f&8)?1:0)|((f&7)>=3?2:0)));
    if(profile==0) return demo_response(t);
    if(profile==1) return !s?2:s==4?(yes?0:1):s==2?(yes?3:4):(yes?5:6);
    uint32_t h=hash32((uint32_t)t*Q+q+UINT32_C(10000019)*(profile-1));
    unsigned r=h%100;
    /* two fixed mixed-player seeds; 10% mistakes, 10% uncertain/noncommittal,
       30% qualified answers, 50% canonical seven-level mapping. */
    if(profile==4 || profile==7){ /* harder: 20% wrong, 15% uncertain, 30% qualified */
        if(r<20)return yes?1:0;
        if(r<35){static const uint8_t u[]={2,8,9,11}; return u[(h>>12)%4];}
        if(r<65){static const uint8_t y[]={3,5,7,10,11},n[]={4,6,8,9};return yes?y[(h>>12)%5]:n[(h>>12)%4];}
    }else{
        unsigned wrong=profile==5?0:profile==6?5:10;
        unsigned uncertain=profile==5?20:10;
        if(r<wrong)return yes?1:0;
        if(r<wrong+uncertain){static const uint8_t u[]={2,8,9,11};return u[(h>>12)%4];}
        if(r<wrong+uncertain+30){static const uint8_t y[]={3,5,7,10,11},n[]={4,6,8,9};return yes?y[(h>>12)%5]:n[(h>>12)%4];}
    }
    return !s?2:s==4?(yes?0:1):s==2?(yes?3:4):(yes?5:6);
}
int main(int argc,char **argv){
    assert(argc==3); int mode=atoi(argv[2]); int selected=atoi(argv[1]); assert(selected>=0 && selected<8);
    FILE*f=fopen("raw.bin","rb");assert(f);assert(fread(raw_matrix,1,N*Q,f)==N*Q);fclose(f);
    printf("profile,target,category,first_guess,rank_at_first,first_correct,first_turn,eventual_turn,questions,guesses,counted\n");
    for(int profile=selected;profile<=selected;profile++){
      memset(response_counts,0,sizeof(response_counts));
      for(uint16_t t=0;t<N;t++){
        random_mode=mode;demo_seed=(uint16_t)(hash32(t+100019u*selected)|1u);assert(start_round(0,t));practice=1;assert(turn==1);int first=-1,rank20=-1,guesses=0,first_turn=0;
        while(phase<WON){assert(pos<56);if(phase==GUESS){uint16_t g=at(0);if(first<0){first_turn=turn;first=g;for(uint16_t i=0;i<ranked;i++)if(at(i)==t){rank20=i+1;break;}}guesses++;step(g==t?RIGHT:WRONG,0);}else{uint8_t a=answer(t,profile);assert(a<12);response_counts[a]++;step(a,0);}}
        printf("%d,%u,%u,%d,%d,%d,%d,%d,%u,%d,%u\n",profile,t,category,first,rank20,first==t,first_turn,phase==WON?turn:0,turn,guesses,counted());
      }
      fprintf(stderr,"profile %d:",profile);for(int a=0;a<12;a++)fprintf(stderr," %s=%llu",names[a],(unsigned long long)response_counts[a]);fprintf(stderr,"\n");
    }
    return 0;
}
