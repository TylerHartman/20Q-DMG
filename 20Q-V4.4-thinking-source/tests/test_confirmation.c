/* Verify native confirmation arithmetic independently of the packed-matrix scan. */
#define main old_rejection_main
#include "test_rejections.c"
#undef main
static int score(uint16_t q){
    int v=0;unsigned leader=flag(group[0],q);
    for(unsigned k=1;k<active;k++){
        unsigned f=flag(group[k],q);int magnitude=(f&2)?2:1;
        v+=((f^leader)&1)?magnitude:-magnitude;
    }
    return v*((leader&2)?2:1);
}
int main(void){
    Split result[6];uint8_t used[46]={0};
    SWITCH_RAM(3);memset(yes_sum,0,Q*2);memset(no_sum,0,Q*2);
    memset(leader_flags,0,Q);
    /* All questions have negative margins for a No leader, except q=3. */
    for(unsigned q=0;q<Q;q++)no_sum[q]=5;
    yes_sum[3]=8;no_sum[3]=2;leader_flags[3]=2;
    assert(rank_questions(result,used,1,0,0));assert(result[0].q==3&&result[0].value==12);
    used[0]|=1u<<3;
    assert(!rank_questions(result,used,1,0,0));
    /* Both directions, weak/strong, exclusions and deterministic ties. */
    memset(used,0,sizeof(used));
    for(unsigned q=0;q<Q;q++){yes_sum[q]=3;no_sum[q]=7;leader_flags[q]=3;}
    leader_flags[2]=1;leader_flags[4]=2;used[0]=1;
    assert(rank_questions(result,used,1,0,0));assert(result[0].q==1&&result[0].value==8);
    unsigned confirmed=0,fallback=0;
    for(uint16_t target=0;target<N;target+=31){
        random_mode=0;start_test();
        while(phase<WON){
            if(phase==GUESS){step(at(0)==target?RIGHT:WRONG,0);continue;}
            if(pos&&active>1&&group[0]==logbook[pos-1].leader){
                int best=-1000;uint16_t bestq=NONE;
                for(uint16_t q=0;q<Q;q++)if(!(asked[q>>3]&(1<<(q&7)))){int v=score(q);if(v>best){best=v;bestq=q;}}
                if(best>=0){confirmed++;assert(shortlist[0].q==bestq&&shortlist[0].value==best);}
                else fallback++;
            }
            uint16_t q=shortlist[0].q;int16_t v=shortlist[0].value;
            step(demo_response(target),0);back();assert(phase==ASK&&shortlist[0].q==q&&shortlist[0].value==v);forward();
        }
    }
    assert(confirmed);printf("PASS: confirmation sign/strength, asked exclusion, fallback, ties, %u real confirmation decisions (%u negative fallbacks), and undo/redo.\n",confirmed,fallback);
}
