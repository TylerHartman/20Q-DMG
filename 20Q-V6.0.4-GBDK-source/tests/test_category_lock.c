#define main previous_tests
#include "test_rejections.c"
#undef main

/* Independently derive primary membership from the original category cells. */
static uint8_t categories[N];
static void check_pool(uint8_t c){
    unsigned count=0;
    SWITCH_RAM(1);
    for(uint16_t t=0;t<N;t++){
        if(categories[t]!=c && c<4)assert(is_rejected(t));
        if(!is_rejected(t))count++;
    }
    assert(count==ranked);
    for(uint16_t i=0;i<ranked;i++)assert(c==4 || categories[at(i)]==c);
    for(uint8_t i=0;i<active;i++)assert(c==4 || categories[group[i]]==c);
}
static void locked_round(uint8_t c,uint8_t noise){
    newgame();category_lock=1;category=c;turn=has_category=1;unknowns=c==4;round_noise=noise;
    SWITCH_RAM(0);category_score(c,scores,bonuses);refresh();
}
int main(void){
    FILE *f=fopen("raw-categories.bin","rb");assert(f);
    unsigned counts[5]={0};
    for(uint16_t t=0;t<N;t++){
        uint8_t best=0,c=4;
        for(uint8_t j=0;j<4;j++){
            int v=fgetc(f);assert(v>=0);uint8_t flag=((v&8)?1:0)|((v&7)>=3?2:0);
            if((flag&1)&&flag>best){best=flag;c=j;}
        }
        categories[t]=c;counts[c]++;
    }
    fclose(f);
    for(uint8_t c=0;c<5;c++)for(uint8_t noise=0;noise<9;noise++){
        locked_round(c,noise);check_pool(c);assert(ranked==(c==4?N:counts[c]));
        Split expected[6];memcpy(expected,shortlist,sizeof(expected));
        if(c<4){choose_balanced();assert(!memcmp(shortlist,expected,sizeof(expected)));}
        else {category_lock=0;opening_questions(c,shortlist);assert(!memcmp(shortlist,expected,sizeof(expected)));category_lock=1;}
        step(0,0);check_pool(c);back();check_pool(c);assert(!memcmp(shortlist,expected,sizeof(expected)));forward();check_pool(c);
    }
    unsigned wins=0,first_wins=0,guesses=0,questions=0;
    for(uint16_t t=0;t<N;t++){
        uint8_t c=categories[t];locked_round(c,0);assert(!excluded(t));
        uint8_t first=1;
        while(phase<WON){
            if(phase==GUESS){uint16_t g=at(0);assert(categories[g]==c);guesses++;
                if(first && g==t)first_wins++;first=0;step(g==t?RIGHT:WRONG,0);
                if(g!=t){assert(excluded(g));back();assert(!excluded(g));check_pool(c);forward();assert(excluded(g));}
            }else step(demo_response(t),0);
            assert(!excluded(t));
            for(uint8_t i=0;i<active;i++)assert(categories[group[i]]==c);
            assert(categories[at(0)]==c);
        }
        if(phase==WON)wins++;questions+=counted();
    }
    newgame();assert(!category_lock && ranked==N);
    printf("PASS: primary membership counts A=%u V=%u M=%u O=%u Unknown=%u; all 45 category/noise combinations; Q2 split parity; Unknown bypass; undo/redo; round reset.\n",counts[0],counts[1],counts[2],counts[3],counts[4]);
    printf("PASS: %u synthetic target rounds, %u exact first guesses, %u eventual wins, %u guesses, mean counted questions %.2f. No cross-category candidates or guesses.\n",N,first_wins,wins,guesses,(double)questions/N);
    return 0;
}
