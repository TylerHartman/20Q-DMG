/* Host-side screen and input simulation for menu redraw behavior. This is not
 * a Game Boy timing emulator. Opening's host font mapping is ASCII identity. */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <assert.h>
#include <string.h>
#include "game.c"
#undef printf
#undef putchar
uint8_t ram_bank,BGP_REG;
extern uint8_t pcm_mode;
enum {PCM_OFF,PCM_ADAPT};
_Alignas(16) uint8_t ram[4][8192];
static char screen[18][20];
static unsigned clears,writes,x,y,read_count,key_count,checks;
static uint8_t keys[100];
static void (*on_press)(unsigned);
static unsigned marquee_test, marquee_frames, marquee_updates;
static unsigned selfplay_test, thinking_steps, thinking_initial, end_reads, initial_status_frames, later_status_frames;
uint8_t random_byte(void){return 73;}
void cls(void){memset(screen,' ',sizeof(screen));clears++;x=y=0;}
void gotoxy(uint8_t xx,uint8_t yy){x=xx;y=yy;}
int pc_putchar(int ch){if(ch=='\n'){x=0;y++;return ch;}if(y<18 && x<20){screen[y][x]=ch;writes++;}if(++x==20){x=0;y++;}return ch;}
int pc_printf(const char*f,...){char text[256];va_list ap;va_start(ap,f);int n=vsnprintf(text,sizeof(text),f,ap);va_end(ap);for(char*p=text;*p;p++)pc_putchar(*p);return n;}
uint8_t joypad(void){if(marquee_test)return marquee_frames>=14*100?J_A:0;if(selfplay_test){if(!memcmp(screen[0],"Self-play complete",18))return (end_reads++&1)?J_B:0;return 0;}unsigned n=read_count++;if(!(n&1))return 0;unsigned i=n/2;assert(i<key_count);if(on_press)on_press(i);return keys[i];}
static void expect(unsigned row,const char*s);
void vsync(void){
    if(marquee_test){marquee_frames++;return;}
    if(!selfplay_test)return;
    if(!memcmp(screen[15],"Self-play:",10)){
        assert(screen[15][10]==' ');assert(screen[15][11]!=' ');
        expect(16,"B Stop Self-Play");expect(17,"");
        if(!has_category){
            static const char *const cat_names[]={"Animal","Vegetable","Mineral","Other","Unknown"};
            unsigned i=0;while(i<5&&screen[8+i][0]!='>')i++;assert(i<5);
            char status[21];snprintf(status,sizeof(status),"Self-play: %s",cat_names[i]);expect(15,status);
            initial_status_frames++;
        }else later_status_frames++;
    }
    if(!memcmp(screen[15],"Thinking...",11)){
        expect(15,"Thinking...");expect(16,"B Stop Self-Play");expect(17,"");
        if(has_category){assert(pos==thinking_steps);thinking_steps++;}else thinking_initial++;
    }
}
void set_bkg_data(uint8_t s,uint8_t n,const uint8_t*d){(void)s;(void)n;(void)d;}
void set_bkg_tiles(uint8_t xx,uint8_t yy,uint8_t w,uint8_t h,const uint8_t*d){if(marquee_test && xx==0 && yy==0 && w==20 && h==1){marquee_updates++;assert(marquee_frames==14*marquee_updates);}for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++)if(yy+j<18&&xx+i<20){uint8_t c=*d++;screen[yy+j][xx+i]=c?c:' ';writes++;}}
void save_stats(void){}
static void init(const uint8_t*k,unsigned n,void(*check)(unsigned)){memcpy(keys,k,n);key_count=n;clears=writes=read_count=0;on_press=check;memset(screen,' ',sizeof(screen));}
static void expect(unsigned row,const char*s){size_t n=strlen(s);assert(n<=20);assert(!memcmp(screen[row],s,n));for(;n<20;n++)assert(screen[row][n]==' ');checks++;}
static unsigned initial;
static void platform_title_checks(unsigned i){(void)i;expect(0,gbc_mode?"20Q V6.0.4 / GBC":"20Q V6.0.4 / DMG");expect(17,"L/R Music On");expect(4,"1,000 quips");}
static void platform_credit_checks(unsigned i){(void)i;expect(0,"20Q Credits");expect(2,"Dec 3 2026  V6.0.4");expect(13,gbc_mode?"GBC Port":"DMG Port");}
static void brain_checks(unsigned i){assert(clears==1);if(i==0){initial=writes;expect(2,">Live ranking");}if(i==1){assert(writes==initial+2);expect(2," Live ranking");expect(10,">Randomize question");}if(i==2){assert(writes==initial+4);expect(10," Randomize question");expect(2,">Live ranking");}if(i==3){assert(writes==initial+4);expect(2,">Live ranking");}}
static void title_checks(unsigned i){assert(clears==1);if(i==0){initial=writes;expect(14,"SELECT Random");expect(17,"L/R Music On");}if(i==1){assert(writes==initial+20);expect(14,"SELECT Deterministic");}if(i==2){assert(writes==initial+40);expect(17,"L/R Music Off");}if(i==3){assert(writes==initial+60);expect(17,"L/R Music On");}if(i==4){assert(writes==initial+60);expect(12,"A Play     B Credits");}}
static void cycle_checks(unsigned i){expect(17,i%2?"L/R Music Off":"L/R Music On");assert(clears==1);}
static void cat_checks(unsigned i){assert(clears==1);if(i==0){initial=writes;expect(8,">Animal");}if(i==1){assert(writes==initial+2);expect(8," Animal");expect(13,">Category Lock: OFF");}if(i==2){assert(writes==initial+4);expect(13," Category Lock: OFF");expect(8,">Animal");}}
static void lock_checks(unsigned i){
    assert(clears==1);
    if(i==0)expect(13," Category Lock: OFF");
    if(i==1)expect(13,">Category Lock: OFF");
    if(i==2)expect(13,">Category Lock: ON");
    if(i==3)expect(13,">Category Lock: OFF");
    if(i==4)expect(13,">Category Lock: ON");
    if(i==5){expect(13," Category Lock: ON");expect(8,">Animal");}
}
static void list_checks(unsigned i){assert(clears==1);expect(0,"Object catalog");expect(10,"START Find by name");if(i==0){initial=writes;expect(2,"1 / 3083");}if(i==1){assert(writes==initial+120);expect(2,"2 / 3083");}if(i==2){assert(writes==initial+120);expect(2,"2 / 3083");}}
static void shortlist_checks(unsigned i){assert(clears==1);expect(0,"Question shortlist");expect(15,"A Split map");if(i==0)expect(2,"1 / 6");if(i==1)expect(2,"2 / 6");if(i==2)expect(2,"1 / 6");}
static void search_checks(unsigned i){assert(clears==1);expect(0,"Find an object");if(i==0){initial=writes;assert(screen[4][6]=='a');}if(i==1){assert(writes==initial+5);assert(screen[4][6]=='b');}if(i==2){assert(writes==initial+10);assert(screen[4][6]=='a');}if(i==3){expect(2,"a");}if(i==4)expect(2,"");}
static void rank_checks(unsigned i){assert(clears==1);expect(0,"Live ranking");expect(16,"A Detail  B Back");assert(screen[4][0]==(i? '2':'1'));}
static void timeline_checks(unsigned i){assert(clears==1);expect(0,"Round timeline");expect(15,"L/R Rewind / redo");expect(2,i==1?"Event 0 of 1":"Event 1 of 1");if(i==1)expect(8,"");else expect(8,"Yes");}
static void preview_checks(unsigned i){assert(clears==1);expect(0,"Look ahead");expect(16,"L/R Try  A Commit");expect(2,i==1?"Vegetable":"Animal");}
static void ahead_checks(unsigned i){assert(clears==1);expect(0,"Look ahead");expect(16,"L/R Try  A Commit");expect(2,i==1?"No":"Yes");}
static void map_checks(unsigned i){assert(clears==1);expect(0,"Map / contenders");expect(17,"A View   B Back");if(i==0)initial=writes;else assert(writes==initial);}
static char predicted_question[5][20];

static void capture_answer_preview(unsigned i){
    expect(2,names[i]);
    if(i+1==key_count){
        expect(10,"Next question");
        memcpy(predicted_question,&screen[11],sizeof(predicted_question));
    }
}

static void setup_rewound_round(void){
    random_mode=0;
    newgame();
    category=0;has_category=1;turn=1;
    SWITCH_RAM(0);category_score(category,scores,bonuses);refresh();
    step(0,0);step(0,0);back();back();
}

static void check_branch_previews(void){
    uint8_t sequence[12];
    for(uint8_t answer=0;answer<12;answer++){
        setup_rewound_round();
        memset(sequence,J_RIGHT,answer);
        sequence[answer]=J_A;
        init(sequence,answer+1,capture_answer_preview);
        ahead();
        assert(pos==1 && logbook[0].action==answer && phase==ASK);
        assert(length==(answer==0?2:1));
        field_words(11,5,N+shortlist[0].q);
        assert(!memcmp(predicted_question,&screen[11],sizeof(predicted_question)));
    }
    setup_rewound_round();
    Event history[2];
    memcpy(history,logbook,sizeof(history));
    randomize_question();
    Split saved[6];
    memcpy(saved,shortlist,sizeof(saved));
    init((uint8_t[]){J_LEFT,J_B},2,NULL);
    ahead();
    expect(2,"Maybe");
    assert(pos==0 && length==2 && !memcmp(history,logbook,sizeof(history)));
    assert(!memcmp(saved,shortlist,sizeof(saved)));
    forward();forward();assert(pos==2 && logbook[1].action==0);
}

/* Match the visible header to its packed pool and exercise the full 200-item cycle. */
static void check_quip_headers(void){
    quip_round();
    static const uint8_t numbers[]={1,5,6,10,11,15,16,20,21,40};
    for(unsigned n=0;n<sizeof(numbers);n++){
        uint8_t number=numbers[n], pool=number>20?4:(number-1)/5;
        uint8_t seen[200]={0};
        for(unsigned event=0;event<200;event++){
            question_heading(0,number,event);
            unsigned found=200;
            for(unsigned i=0;i<200;i++){
                unsigned index=pool*200+i;
                const uint8_t *base=ROM(index<500?57:58,0);
                const uint8_t *entry=base+2*(index%500);
                const char *text=(const char *)base+entry[0]+256*entry[1];
                char field[21];
                snprintf(field,sizeof(field),"%-20.20s",text);
                if(!memcmp(screen[0],field,20) && !seen[i]){found=i;break;}
            }
            assert(found<200);seen[found]=1;
        }
    }
    question_heading(1,20,21);expect(0,"My guess");assert(!quip_active);
}
int main(void){
    check_quip_headers();
    question_heading(0,1,0);marquee_frames=marquee_updates=0;marquee_test=1;
    assert(screen_input()==J_A);marquee_test=0;
    assert(marquee_updates==100 && marquee_frames==1400);
    puts("PASS: 100 consecutive marquee steps at 14 frames each, including multiple wraps.");
    check_branch_previews();
    init((uint8_t[]){J_UP,J_DOWN,J_LEFT,J_A},4,brain_checks);assert(brain_pick(0)==0);
    uint8_t random=1;init((uint8_t[]){J_SELECT,J_RIGHT,J_LEFT,J_UP,J_A},5,title_checks);assert(title_input(&random)==J_A&&random==0);
    init((uint8_t[]){J_RIGHT,J_RIGHT,J_RIGHT,J_LEFT,J_LEFT,J_LEFT,J_A},7,cycle_checks);assert(title_input(&random)==J_A);
    for(gbc_mode=0;gbc_mode<2;gbc_mode++){
        pcm_mode=PCM_ADAPT;init((uint8_t[]){J_A},1,platform_title_checks);assert(title_input(&random)==J_A);
        init((uint8_t[]){J_B},1,platform_credit_checks);credits();
    }gbc_mode=0;
    init((uint8_t[]){J_UP,J_DOWN,J_A},3,cat_checks);assert(category_prompt(0,NONE)==0);
    category_lock=0;
    init((uint8_t[]){J_UP,J_A,J_A,J_A,J_DOWN,J_A},6,lock_checks);assert(category_prompt(0,NONE)==0 && category_lock);
    newgame();assert(!category_lock);
    init((uint8_t[]){J_DOWN,J_SELECT,J_B},3,list_checks);catalog();
    newgame();init((uint8_t[]){J_RIGHT,J_LEFT,J_B},3,shortlist_checks);candidates();
    init((uint8_t[]){J_RIGHT,J_LEFT,J_A,J_B,J_B},5,search_checks);assert(search_prefix(9)==9);
    random_mode=0;newgame();category=0;has_category=1;turn=1;SWITCH_RAM(0);category_score(category,scores,bonuses);refresh();
    step(0,0);assert(pos==1&&phase==ASK);
    init((uint8_t[]){J_DOWN,J_B},2,rank_checks);ranks();
    init((uint8_t[]){J_LEFT,J_RIGHT,J_B},3,timeline_checks);timeline();assert(pos==1);
    init((uint8_t[]){J_RIGHT,J_LEFT,J_B},3,preview_checks);assert(preview_category(0)==5);
    init((uint8_t[]){J_RIGHT,J_LEFT,J_B},3,ahead_checks);ahead();assert(pos==1&&length==1);
    init((uint8_t[]){J_DOWN,J_B},2,map_checks);map_view(shortlist[0].q,0);
    cls();text_block(4,4,"Longer text that wraps across two lines");expect(4,"Longer text that");expect(5,"wraps across two");expect(6,"lines");expect(7,"");text_block(4,4,"Short");expect(4,"Short");expect(5,"");expect(6,"");
    text_block(4,3,"123456789012345678901234567890");expect(4,"12345678901234567890");expect(5,"1234567890");expect(6,"");
    selfplay_test=1;thinking_initial=thinking_steps=end_reads=0;random_mode=0;
    game(1,0);selfplay_test=0;
    assert(phase==WON||phase==STUMPED);assert(thinking_initial==1);assert(thinking_steps==pos);assert(thinking_steps>1);assert(initial_status_frames==90);assert(later_status_frames==45*thinking_steps);
    printf("PASS: identical self-play status/stop rows on opening and later questions; %u opening and %u later display frames.\n",initial_status_frames,later_status_frames);
    printf("PASS: self-play Thinking message for initial category and all %u subsequent answers/guesses.\n",thinking_steps);
    printf("PASS: %u screen-content checks, title mode/music row updates, brain/category two-character cursor, catalog/shortlist paging, search picker, rank/timeline/ahead/map screens, and padded/wrapped text.\n",checks);
    return 0;
}
