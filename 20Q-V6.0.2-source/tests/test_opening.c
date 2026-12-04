#define main previous_tests
#include "test_rejections.c"
#undef main
int main(void){
    Split preview[6];
    unsigned varied=0;
    for(uint8_t c=0;c<5;++c){
        for(uint8_t pick=0;pick<6;++pick){
            uint16_t q2=0,q3=0,first_random=0;
            for(uint8_t mode=0;mode<=8;++mode){
                newgame(); random_mode=(mode!=0);round_noise=mode;category=c;opening_pick=pick;
                opening_questions(c,preview);
                turn=has_category=1;unknowns=(c==4);
                SWITCH_RAM(0);category_score(c,scores,bonuses);refresh();
                assert(shortlist[0].q==preview[0].q);
                q2=shortlist[0].q;
                if(mode && !pick){
                    choose_balanced();
                    assert(!memcmp(shortlist,preview,sizeof(preview)));
                }
                if(mode==1)first_random=q2;
                if(!pick && mode>1 && first_random!=q2)++varied;
                step(0,0);
                q3=shortlist[0].q;
                back();assert(shortlist[0].q==q2);
                forward();assert(shortlist[0].q==q3);
            }
        }
    }
    assert(varied>0);
    printf("%u Q2 differences across 35 comparisons against the first random phase.\n",varied);
    puts("PASS: previews, committed opening, later selection and undo/redo for all 30 category/pick pairs");
    return 0;
}
