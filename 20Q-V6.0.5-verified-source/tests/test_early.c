#define main old_rejection_main
#include "test_rejections.c"
#undef main
/* Verify synthetic score-gap boundaries and the full reversible event path. */
static void set_gap(uint8_t t,int16_t gap){
    newgame();has_category=1;category=0;turn=t;pos=length=1;
    logbook[0].action=0;logbook[0].leader=NONE;
    for(uint16_t j=0;j<N;j++)scores[j]=-30;
    scores[0]=70;scores[1]=70-gap;
    refresh();
}
int main(void){
    set_gap(5,27);assert(active==2&&phase==ASK);
    set_gap(6,26);assert(active==2&&phase==ASK);
    set_gap(6,27);assert(active==2&&phase==GUESS);
    set_gap(5,60);assert(active==1&&phase==GUESS);
    set_gap(20,0);assert(phase==GUESS);
    unsigned early=0,guesses=0,maxevents=0;
    for(uint16_t target=0;target<N;target+=11){
        random_mode=0;start_test();uint8_t seen[N]={0};
        while(phase<WON){assert(pos<56);
            if(phase==GUESS){uint16_t g=at(0);uint8_t before=turn;
                assert(!seen[g]);seen[g]=1;guesses++;early+=turn<20;
                /* Deliberately reject every guess, even the correct one. */
                step((turn&1)?WRONG:CLOSE,0);assert_absent(g);
                back();assert(phase==GUESS&&at(0)==g&&turn==before&&!excluded(g));
                forward();assert_absent(g);assert(phase==ASK||phase==STUMPED);
            }else step(demo_response(target),0);
            if(pos>maxevents)maxevents=pos;
        }
        assert(phase==STUMPED&&turn==30);
    }
    printf("PASS: early thresholds, %u guesses (%u early), all rejected, no repetitions, undo/redo, maximum history %u events.\n",guesses,early,maxevents);
    return 0;
}
