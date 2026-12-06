#define main old_rejection_main
#include "test_rejections.c"
#undef main
int main(void){
    start_test();assert(counted()==1);uint16_t q=shortlist[0].q;
    step(2,0);assert(turn==2&&counted()==1&&(asked[q>>3]&(1<<(q&7))));
    uint16_t next=shortlist[0].q;back();assert(turn==1&&counted()==1&&shortlist[0].q==q);forward();assert(turn==2&&counted()==1&&shortlist[0].q==next);
    newgame();has_category=1;category=4;turn=unknowns=1;refresh();assert(active==0&&phase==ASK);
    for(int i=0;i<6;i++){assert(shortlist[i].q<Q);for(int j=0;j<i;j++)assert(shortlist[i].q!=shortlist[j].q);}
    while(phase==ASK){uint16_t prev=shortlist[0].q;step(2,0);assert(counted()==0);assert(asked[prev>>3]&(1<<(prev&7)));if(phase==ASK)assert(!(asked[shortlist[0].q>>3]&(1<<(shortlist[0].q&7))));}
    assert(turn==40&&phase==GUESS);step(CLOSE,0);assert(phase==STUMPED);
    for(int mode=0;mode<2;mode++)for(uint16_t target=0;target<N;target+=31){random_mode=mode;demo_seed=target+1;start_test();round_noise=mode?1+random_index(8):0;refresh();uint8_t seen[N]={0};while(phase<WON){assert(pos<56);uint8_t a=phase==GUESS? (at(0)==target?RIGHT:WRONG): ((pos%7)==1?2:demo_response(target));uint16_t id=phase==GUESS?at(0):shortlist[0].q;uint8_t saved=phase,ct=counted();if(saved==GUESS){assert(!seen[id]);seen[id]=1;}step(a,0);uint8_t after=phase;uint16_t afterid=phase==GUESS?at(0):shortlist[0].q;back();assert(phase==saved&&counted()==ct&&(phase==GUESS?at(0):shortlist[0].q)==id);forward();assert(phase==after&&(phase>=WON||(phase==GUESS?at(0):shortlist[0].q)==afterid));}}
    puts("PASS: Unknown counter, empty candidate fallback, 40-prompt cap, uniqueness, seeded random/deterministic undo/redo.");return 0;
}
