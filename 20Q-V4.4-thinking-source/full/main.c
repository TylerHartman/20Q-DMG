#include <gb/gb.h>
#include <gbdk/console.h>
#include <gbdk/font.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define N 3083
#define Q 365
#define NONE 65535u
#define BUILD_DATE "2026-12-01"
#define RAM(type,addr) ((type *)(addr))
#define order RAM(uint16_t,0xA000)
#define hist RAM(uint16_t,0xB840)
#define rejected RAM(uint8_t,0xBCC0)
#define SCORE_MAX 280
#define bonuses RAM(uint16_t,0xA010)
#define previous_rank RAM(uint16_t,0xA000)
#define yes_sum RAM(int16_t,0xA000)
#define no_sum RAM(int16_t,0xA300)
#define leader_flags RAM(uint8_t,0xA600)
#define rom_bank(b) (rROMB0=(uint8_t)(b))
typedef struct {uint16_t q; int16_t yes,no,value;} Split;
void credits(void) BANKED;
uint8_t category_prompt(uint8_t selected, uint16_t target) BANKED;
void category_score(uint8_t category,int16_t *scores,uint16_t *bonus) BANKED;
void opening_list(uint8_t category,Split *dest) BANKED;
uint8_t rank_questions(Split *dest,const uint8_t *asked,uint8_t confirm,uint8_t noise,uint8_t pos) BANKED;
void fallback_questions(Split *dest,const uint8_t *asked,uint16_t seed) BANKED;
static uint8_t category, has_category;
typedef struct {uint16_t id,leader; uint8_t action;} Event;
enum {RIGHT=12, WRONG, CLOSE};
enum {ASK, GUESS, WON, STUMPED};
static const char *const names[]={"Yes","No","Unknown","Probably","Doubtful","Sometimes","Rarely","Usually","Depends","Irrelevant","Partly","Maybe","Right","Wrong","Close"};
static const uint8_t side[]={1,0,1,1,0,1,0,1,0,0,1,1};
static const uint8_t reward[]={4,4,0,3,3,2,4,4,2,1,2,1};
static const uint8_t cost[]={4,4,0,1,1,0,2,2,0,0,0,0};
static int16_t scores[N],weights[20];
static uint16_t group[20],inplay,ranked,tracked;
static uint8_t active,asked[46],turn,phase,pos,length,recorded,practice,unknowns;
static Event logbook[56];
static Split shortlist[6];
static char buf[96];
static uint16_t demo_seed;
static uint8_t counted(void){return turn-unknowns;}
static uint8_t random_mode, opening_pick, round_noise;
uint8_t input(void){uint8_t k;while(joypad())vsync();while(!(k=joypad()))vsync();return k;}
void line(uint8_t y,const char *s){gotoxy(0,y);while(*s)putchar(*s++);}
void page(const char*s){cls();line(0,s);}
static void phrase(uint16_t id){
    const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+3u*id);
    uint8_t b; volatile uint16_t address;
    rom_bank(45);b=*p++;address=p[0]|((uint16_t)p[1]<<8);rom_bank(b);
    strncpy(buf,(const char*)address,sizeof(buf)-1);buf[sizeof(buf)-1]=0;
}
static void words(uint8_t y,uint16_t id){
    char*p,*end;uint8_t col=0;
    phrase(id);p=buf;gotoxy(0,y);
    while(*p){while(*p==' ')p++;end=p;while(*end && *end!=' ')end++;
        if(col && col+1+(end-p)>20){gotoxy(0,++y);col=0;}
        if(col){putchar(' ');col++;}
        while(p!=end){putchar(*p++);col++;}
    }
}
static uint8_t flag(uint16_t t,uint16_t q){
    const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(t%128u)*92u+(q>>2));
    rom_bank(20+(t>>7));return (*p>>(2*(q&3)))&3;
}
static uint16_t at(uint16_t rank){SWITCH_RAM(1);return order[rank];}
static uint8_t is_rejected(uint16_t id){return rejected[id>>3]&(1<<(id&7));}
static void snapshot(void){
    uint16_t i,t;
    for(i=0;i<ranked;i++){t=at(i);SWITCH_RAM(2);previous_rank[t]=i;}
}
static void apply(Event e,int8_t dir){
    uint16_t t,q=e.id; uint8_t a=e.action,mask=1<<(q&7);
    if(a>=12){
        if(a==WRONG || a==CLOSE){SWITCH_RAM(1);if(dir>0)rejected[q>>3]|=mask;else rejected[q>>3]&=~mask;}
        return;
    }
    if(dir>0){turn++;if(has_category && a==2)unknowns++;asked[q>>3]|=mask;}else{turn--;if(has_category && a==2)unknowns--;asked[q>>3]&=~mask;}
    int16_t delta[4];int8_t gain[4];
    for(t=0;t<4;t++){int8_t g=((t&1)==side[a])?reward[a]:0;
        int8_t d=((t&1)==side[a])?g:-(int8_t)cost[a];
        if(t&2){g*=2;d*=2;}gain[t]=g*dir;delta[t]=d*dir;}
    const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(q%20u)*771u);
    rom_bank(1+q/20u);SWITCH_RAM(0);
    uint8_t bits=0,f;
    for(t=0;t<N;t++){if(!(t&3))bits=*p++;f=bits&3;bits>>=2;scores[t]+=delta[f];bonuses[t]+=gain[f];}
}
/* Native rand() is an LCG; its low three bits cycle through these
 * eight values. Use state-local phase to make undo/redo reproducible. */
static const uint8_t noise_cycle[]={0,1,6,7,4,5,2,3};
static int16_t evidence(uint16_t t){
    int16_t w=scores[t];
    if(has_category && pos && logbook[pos-1].leader==t)w+=counted()<9?counted()+1:10;
    return w;
}
static int16_t rank_score(uint16_t t){
    int16_t w=evidence(t);
    if(round_noise){int16_t v=w+noise_cycle[(t+pos+round_noise)&7];
        if(w<0 && v>=0)return -1;return v;}
    return w;
}
static void rank_all(void){
    uint16_t t,i,n=0;int16_t bin,drop,keep,best,w;
    SWITCH_RAM(1);memset(hist,0,(2*SCORE_MAX+1)*2);inplay=0;
    for(t=0;t<N;t++)if(!is_rejected(t)){hist[SCORE_MAX+rank_score(t)]++;if(evidence(t)>=0)inplay++;}
    for(bin=2*SCORE_MAX;bin>=0;bin--){i=hist[bin];hist[bin]=n;n+=i;}
    ranked=n;
    for(t=0;t<N;t++)if(!is_rejected(t))order[hist[SCORE_MAX+rank_score(t)]++]=t;
    best=rank_score(order[0]);drop=best/3;keep=best-drop-32-(counted()==18?16:0);if(keep<0)keep=0;
    active=0;
    for(i=0;i<20;i++){t=order[i];w=rank_score(t);if(w<0 || w-drop<=keep)break;
        group[i]=t;weights[i]=w-drop;active++;}
    if(!active && !has_category){active=20;for(i=0;i<20;i++){group[i]=order[i];weights[i]=rank_score(group[i]);}}
}
static void question_split(uint16_t q){
    uint8_t k,f;uint16_t t;int16_t yes=0,no=0,w;
    for(k=0;k<active;k++){t=group[k];f=flag(t,q);w=weights[k];if(f&2)w+=w*2;if(f&1)yes+=w;else no+=w;}
    shortlist[0].q=q;shortlist[0].yes=yes;shortlist[0].no=no;shortlist[0].value=yes<no?2*yes-no:2*no-yes;
}
static void randomize_question(void){
    uint16_t q=((uint16_t)DIV_REG<<8)^LY_REG;
    if(phase!=ASK)return;
    q%=Q;while(asked[q>>3]&(1<<(q&7)))q=(q+1)%Q;
    question_split(q);
}
static void choose(void){
    uint8_t k,confirm;uint16_t q,t;int16_t w;uint8_t bits=0,f;
    if(!pos && !has_category){opening_list(5,shortlist);
        if(opening_pick){Split first=shortlist[0];shortlist[0]=shortlist[opening_pick];shortlist[opening_pick]=first;}
        return;}
    /* PSP 0xf9a8: try confirmation when the leader remains unchanged. */
    confirm=0; /* V4.4: balanced selection only, based on robustness benchmark. */
    if(!active){fallback_questions(shortlist,asked,(uint16_t)(0x20d1u+pos*251u+round_noise*997u));return;}
    do {
        SWITCH_RAM(3);memset(yes_sum,0,Q*2);memset(no_sum,0,Q*2);
        for(k=0;k<active;k++){t=group[k];rom_bank(20+(t>>7));
            const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(t&127)*92u);
            for(q=0;q<Q;q++){if(!(q&3))bits=*p++;f=bits&3;bits>>=2;
                if(confirm && !k){leader_flags[q]=f;continue;}
                w=confirm?1:weights[k];
                if(f&2)w+=confirm?1:w*2;
                if(f&1)yes_sum[q]+=w;else no_sum[q]+=w;
            }
        }
        if(rank_questions(shortlist,asked,confirm,round_noise,pos))break;
        if(!confirm){fallback_questions(shortlist,asked,(uint16_t)(0x20d1u+pos*251u+round_noise*997u));break;}
        confirm=0; /* negative confirmation score: use balanced selection */
    }while(1);
    if(!pos && opening_pick){Split first=shortlist[0];shortlist[0]=shortlist[opening_pick];shortlist[opening_pick]=first;}
}
static void refresh(void){
    uint8_t last=pos?logbook[pos-1].action:0;
    rank_all();
    /* Native counter excludes Unknown; display count and history cap are separate. */
    phase=(pos && last==RIGHT)?WON:pos>=55?STUMPED:
        (last>=12 && (counted()>=30 || turn>=40))?STUMPED:
        (last<12 && (counted()>=20 || turn>=40 || (has_category && pos &&
          (active==1 || (active>=2 && counted()>=6 && rank_score(at(0))-rank_score(at(1))>=27)))))?GUESS:ASK;
    if(phase==ASK){choose();if(pos<length && logbook[pos].action<12 && shortlist[0].q!=logbook[pos].id)question_split(logbook[pos].id);}
}
static void step(uint8_t action,uint8_t preview){
    Event e;e.id=(action<12)?shortlist[0].q:at(0);e.action=action;e.leader=evidence(at(0))>0?at(0):NONE;
    if(!preview && pos<length && (logbook[pos].id!=e.id || logbook[pos].action!=action))length=pos;
    logbook[pos++]=e;if(pos>length)length=pos;apply(e,1);refresh();
}
static void back(void){if(pos){apply(logbook[--pos],-1);refresh();}}
static void forward(void){if(pos<length){apply(logbook[pos++],1);refresh();}}
static uint16_t next_random(void){
    if(!demo_seed)demo_seed=((uint16_t)DIV_REG<<8) | LY_REG | 1u;
    demo_seed ^= demo_seed << 7;
    demo_seed ^= demo_seed >> 9;
    demo_seed ^= demo_seed << 8;
    return demo_seed;
}
static uint8_t random_opening(uint8_t choices){
    uint16_t value,limit=65535u-(65535u%choices);
    do{value=next_random();}while(value>limit);
    return (value-1u)%choices;
}
static uint8_t demo_response(uint16_t target){
    uint8_t f=flag(target,shortlist[0].q);
    if(f&1)return (f&2)?0:3;
    return (f&2)?1:4;
}
static void newgame(void){
    category=4;has_category=0;opening_pick=0;round_noise=0;
    memset(scores,0,sizeof(scores));memset(asked,0,sizeof(asked));SWITCH_RAM(0);memset(bonuses,0,N*2);
    SWITCH_RAM(1);memset(rejected,0,(N+7)/8);turn=pos=length=recorded=practice=unknowns=0;tracked=NONE;refresh();
}
uint32_t *wins(void){SWITCH_RAM(0);return RAM(uint32_t,0xBF04);}
static void record(void){if(!recorded && !practice){uint8_t player=(phase==STUMPED||counted()>20);
    uint32_t*p=wins();if(p[player]!=0xffffffffUL)p[player]++;recorded=1;}}
void decimal32(uint32_t v){char d[10];uint8_t i=0;do{d[i++]='0'+(v%10);v/=10;}while(v);while(i)putchar(d[--i]);}
void stats(void) BANKED;
static void details(uint16_t t){
    uint16_t i,b;page("Target detail");words(2,t);
    for(i=0;i<ranked && at(i)!=t;i++);
    gotoxy(0,6);if(i==ranked)printf("Rejected");else printf("Rank %u / %u",i+1,ranked);
    SWITCH_RAM(0);b=bonuses[t];gotoxy(0,8);printf("Bonus %u\nPenalty %u\nScore %d",(unsigned)b,(unsigned)(b-scores[t]),scores[t]);
    if(has_category && phase<WON){gotoxy(0,11);printf("Rank score %d",rank_score(t));}
    if(phase==ASK){uint8_t f=flag(t,shortlist[0].q);gotoxy(0,12);printf("Expects %s %s",f&2?"strong":"weak",f&1?"yes":"no");}
    line(15,"A Track  B Back");if(input()&J_A)tracked=t;
}
static void ranks(void){
    uint16_t index=0,i,t;uint8_t k;
    if(pos){Event e=logbook[--pos];apply(e,-1);rank_all();snapshot();apply(e,1);++pos;rank_all();}
    else snapshot();
    while(1){page("Live ranking");gotoxy(0,2);printf("%u in play",inplay);
        for(i=0;i<5 && index+i<ranked;i++){t=at(index+i);phrase(t);buf[14]=0;gotoxy(0,4+i*2);printf("%u %s",index+i+1,buf);}
        t=at(index);SWITCH_RAM(2);gotoxy(0,14);printf("Move %d Score %d",(int)(previous_rank[t]-index),rank_score(t));
        line(16,"A Detail  B Back");k=input();if(k&J_B)return;if(k&J_A)details(t);
        if(k&J_DOWN && index+1<ranked)index++;if(k&J_UP && index)index--;
        if(k&J_RIGHT)index=index+15<ranked?index+15:ranked-1;if(k&J_LEFT)index=index>15?index-15:0;}
}
static void map_view(uint16_t q,uint8_t mode);
static void candidates(void){
    uint8_t i=0,k;while(1){page("Question shortlist");gotoxy(0,2);printf("%u / 6",(unsigned)i+1);words(4,N+shortlist[i].q);
        gotoxy(0,9);printf("Yes %d\nNo  %d\nQuestion score %d",shortlist[i].yes,shortlist[i].no,shortlist[i].value);
        line(15,"A Split map");line(16,"L/R Change  B Back");k=input();if(k&J_A)map_view(shortlist[i].q,1);if(k&J_B)return;if(k&J_RIGHT)i=(i+1)%6;if(k&J_LEFT)i=(i+5)%6;}
}
static void ahead(void){
    uint8_t i=0,k,a,oldlen=length;Event old=logbook[pos];
    while(1){a=phase==GUESS?(12+i):i;page("Look ahead");line(2,names[a]);step(a,1);
        if(phase==STUMPED)line(5,"Player wins");else if(phase==WON)line(5,"Correct guess");else{
            gotoxy(0,4);printf("%u in play",inplay);line(6,"Leader");words(7,at(0));
            line(10,phase==GUESS?"Next guess":"Next question");words(11,phase==GUESS?at(0):N+shortlist[0].q);}
        back();length=oldlen;logbook[pos]=old;line(16,"L/R Try  A Commit");line(17,"B Back");k=input();
        if(k&J_B)return;if(k&J_A){step(a,0);return;}if(k&J_RIGHT)i=(i+1)%3;if(k&J_LEFT)i=(i+2)%3;}
}
static void map_view(uint16_t q,uint8_t mode){
    uint8_t k,x,y,bit,v,old;uint16_t t,offset,lead=at(0);
    uint8_t *pixels=RAM(uint8_t,0xA000), *occupied=pixels+1280;
    uint8_t previous_palette=BGP_REG;
    static const char *const split_key[]={"Strong no","Weak no","Weak yes","Strong yes"};
    static const char *const rank_key[]={"Rejected","Ruled out","In play","Lead/track"};
    while(1){
        page(mode?"Map / answer split":"Map / contenders");SWITCH_RAM(3);memset(occupied,0,640);
        for(offset=0;offset<1280;offset+=2){pixels[offset]=mode?255:0;pixels[offset+1]=0;}
        BGP_REG=0xE4;
        for(t=0;t<N;t++){
            if(mode){uint8_t f=flag(t,q);v=(f&1)?(f&2?3:2):(f&2?0:1);}
            else {SWITCH_RAM(1);v=is_rejected(t)?0:(evidence(t)>=0?2:1);SWITCH_RAM(3);}
            if(!mode && (t==lead || t==tracked))v=3;
            rom_bank(55);const volatile uint8_t*p=(const volatile uint8_t*)(0x4000+2*t);
            x=p[0];y=p[1];offset=16*((y>>3)*10+(x>>3))+2*(y&7);bit=128>>(x&7);
            old=((pixels[offset]&bit)?1:0)+((pixels[offset+1]&bit)?2:0);
            if(!(occupied[offset>>1]&bit) || v>old){occupied[offset>>1]|=bit;pixels[offset]&=~bit;pixels[offset+1]&=~bit;
                if(v&1)pixels[offset]|=bit;if(v&2)pixels[offset+1]|=bit;}
        }
        set_bkg_data(128,80,pixels);
        uint8_t tiles[10];for(y=0;y<8;y++){for(x=0;x<10;x++)tiles[x]=128+y*10+x;set_bkg_tiles(5,1+y,10,1,tiles);}
        for(v=0;v<4;v++){
            uint8_t tile[16],id=208+v;
            for(y=0;y<8;y++){
                uint8_t edge=(y==0 || y==7)?255:129;
                tile[2*y]=edge|((v&1)?255:0);tile[2*y+1]=edge|((v&2)?255:0);
            }
            set_bkg_data(id,1,tile);set_bkg_tiles(1,9+v,1,1,&id);
            gotoxy(3,9+v);printf("%s",mode?split_key[v]:rank_key[v]);
        }
        if(mode)words(13,N+q);line(17,"A View   B Back");k=input();if(k&J_B){BGP_REG=previous_palette;return;}if((k&J_A)&&phase==ASK)mode^=1;
    }
}
static void timeline(void){
    uint8_t k;while(1){page("Round timeline");gotoxy(0,2);printf("Event %u of %u",(unsigned)pos,(unsigned)length);
        if(pos){Event e=logbook[pos-1];words(4,e.action<12?N+e.id:e.id);line(8,names[e.action]);}
        if(turn){line(10,"Leader");words(11,at(0));}
        line(15,"L/R Rewind / redo");line(16,"A Play here  B End");k=input();
        if(k&J_LEFT)back();if(k&J_RIGHT)forward();if(k&J_A){if(recorded)practice=1;return;}
        if(k&J_B){while(pos<length)forward();return;}}
}
static uint16_t catalog_id(uint16_t i){
    rom_bank(56);return ((const uint16_t*)0x4000)[i];
}
/* Called from the search screen in bank 62. */
char *catalog_name(uint16_t index){
    phrase(catalog_id(index));
    rom_bank(62);
    return buf;
}
uint16_t search_prefix(uint16_t previous) BANKED;
static void catalog(void){
    uint16_t i=0,t;uint8_t k;
    while(1){t=catalog_id(i);page("Object catalog");gotoxy(0,2);printf("%u / %u",i+1,N);words(5,t);
        line(10,"START Find by name");line(11,"Up/down  1 object");line(12,"L/R      50 objects");line(15,"A Details  B Back");
        k=input();if(k&J_B)return;if(k&J_START)i=search_prefix(i);if(k&J_A)details(t);if(k&J_DOWN)i=(i+1)%N;if(k&J_UP)i=(i+N-1)%N;
        if(k&J_RIGHT)i=(i+50)%N;if(k&J_LEFT)i=(i+N-50)%N;}
}
static const char codes[]="YNUPDSRWKITBrwc";
static void replay_code(void){
    page("Web replay code");line(2,"Use after #g= in");line(3,"the web game URL.");
    for(uint8_t i=0;i<length;i++){gotoxy(i%18,6+i/18);putchar(codes[logbook[i].action]);}
    line(13,"Includes all events");line(16,"B Back");input();
}
uint8_t edit_replay(uint8_t *sequence) BANKED;
static uint8_t import_code(void){
    uint8_t sequence[41];
    uint8_t count=edit_replay(sequence);
    if(count==255)return 0;
    newgame(); practice=1;
    page("Importing replay");
    for(uint8_t i=0;i<count;++i){
        gotoxy(0,2);printf("Event %u of %u",(unsigned)i+1,(unsigned)count);
        step(sequence[i],0);
    }
    return 1;
}
static const char *const category_names[]={"Animal","Vegetable","Mineral","Other","Unknown"};
static uint8_t preview_category(uint8_t selected){
    Split options[6];
    while(1){
        opening_list(selected,options);
        page("Look ahead");line(2,category_names[selected]);
        line(5,"Question 2");words(7,N+options[0].q);
        line(16,"L/R Try  A Commit");line(17,"B Back");
        uint8_t k=input();
        if(k&J_B)return 5;
        if(k&J_A)return selected;
        if(k&J_LEFT)selected=(selected+4)%5;
        if(k&J_RIGHT)selected=(selected+1)%5;
    }
}
enum { BRAIN_BACK, BRAIN_IMPORT, BRAIN_CATEGORY, BRAIN_RANDOM };
static uint8_t brain(uint8_t opening){
    static const char *const items[]={"Live ranking","Look ahead","Question shortlist","Brain map","Target catalog","Tracked object","Round timeline","Lifetime record","Import web replay","Randomize question"};
    uint8_t i=0,k;
    while(1){
        page("Brain");
        for(uint8_t n=0;n<10;n++){gotoxy(0,n+2);putchar(n==i?'>':' ');printf("%s",items[n]);}
        line(16,"A Open   B Play");k=input();
        if(k&J_B)return BRAIN_BACK;
        if(k&J_UP)i=(i+9)%10;
        if(k&J_DOWN)i=(i+1)%10;
        if(!(k&J_A))continue;
        switch(i){
        case 0:ranks();break;
        case 1:
            if(opening){
                uint8_t choice=preview_category(category);
                if(choice<5){category=choice;return BRAIN_CATEGORY;}
            }else if(phase<=GUESS){ahead();return BRAIN_BACK;}
            break;
        case 2:if(phase==ASK)candidates();break;
        case 3:map_view(shortlist[0].q,0);break;
        case 4:catalog();break;
        case 5:if(tracked==NONE)catalog();else details(tracked);break;
        case 6:timeline();return BRAIN_BACK;
        case 7:stats();break;
        case 8:if(import_code())return BRAIN_IMPORT;break;
        case 9:if(opening)return BRAIN_RANDOM;
            if(phase==ASK){randomize_question();return BRAIN_BACK;}break;
        }
    }
}
static uint8_t start_round(uint8_t selected,uint16_t target){
    uint8_t shuffle=0;
    newgame();
    while(1){
        selected=category_prompt(selected,target);
        if(selected<8)break;
        selected-=8;
        category=selected;opening_list(selected,shortlist);
        uint8_t result=brain(1);
        if(result==BRAIN_IMPORT)return 1;
        if(result==BRAIN_CATEGORY){selected=category;break;}
        if(result==BRAIN_RANDOM)shuffle=1;
    }
    if(selected==5)return 0;
    line(15,"Thinking...       ");
    vsync();
    category=selected;has_category=1;turn=1;unknowns=(selected==4);
    SWITCH_RAM(0);category_score(category,scores,bonuses);
    round_noise=random_mode?(1+random_opening(8)):0;
    opening_pick=shuffle?1+random_opening(5):(random_mode && category==4?random_opening(6):0);
    refresh();
    return 1;
}
static void game(uint8_t imported,uint8_t selfplay,uint16_t target){
    uint8_t sel=0,k,n,action=0;if(!imported){if(!start_round(0,selfplay?target:NONE))return;}if(selfplay)practice=1;
    while(1){
        if(phase>=WON){
            if(selfplay){page("Self-play complete");line(2,phase==WON?"20Q guessed it":"20Q was stumped");words(4,target);
                line(13,"A Play again");line(15,"B Title");k=input();if(k&J_B)return;
                if(k&J_A){target=(next_random()%N);if(!start_round(0,target))return;practice=1;}continue;}
            record();page(phase==WON&&counted()<=20?"20Q Wins":"Player Wins");gotoxy(0,3);printf("%u questions",(unsigned)counted());
            if(phase==WON)words(6,logbook[pos-1].id);else line(6,"You stumped it.");
            line(12,"SELECT Inspect");line(14,"A New round");line(16,"B Title");k=input();if(k&J_B)return;if(k&J_A){if(!start_round(0,NONE))return;}if(k&J_SELECT)brain(0);sel=0;continue;}
        n=phase==GUESS?3:12;if(sel>=n)sel=0;
        page(phase==GUESS?"My guess":"Twenty questions");gotoxy(0,2);printf("%s %u",phase==GUESS?"After question":"Question",(unsigned)(counted()+(phase==ASK)));
        words(4,phase==GUESS?at(0):N+shortlist[0].q);
        if(selfplay){
            if(phase==GUESS){
                action=at(0)==target ? RIGHT : WRONG;
                sel=action-RIGHT;
            }else{
                action=demo_response(target);
                sel=action;
            }
        }
        for(uint8_t a=0;a<n;a++){
            uint8_t x=a<6?0:(a==9?9:10);
            gotoxy(x,8+a%6);putchar(sel==a?'>':' ');printf("%s",names[phase==GUESS?12+a:a]);
        }
        if(selfplay){
            line(15,"Self-play:");gotoxy(11,15);printf("%s",names[action]);line(16,"B Stop Self-Play");
            for(uint8_t frame=0;frame<45;frame++){vsync();if(joypad()&J_B)return;}
            step(action,0);sel=0;continue;
        }
        line(15,"A Enter  B Undo");line(16,"SELECT Brain");line(17,"START Menu");k=input();
        uint8_t rows=n==3?3:6,base=sel>=6?6:0;
        if(k&J_UP)sel=base+(sel-base+rows-1)%rows;
        if(k&J_DOWN)sel=base+(sel-base+1)%rows;
        if(n==12 && (k&(J_LEFT|J_RIGHT)))sel=(sel+6)%12;
        if(k&J_A){line(15,"Thinking...       ");step(phase==GUESS?12+sel:sel,0);sel=0;}
        if(k&J_B){if(has_category && !pos){if(!start_round(category,NONE))return;}else back();sel=0;}if(k&J_SELECT){brain(0);sel=0;}
        if(k&J_START){page("Paused");line(5,"A Resume");line(7,"B Title");if(input()&J_B)return;}
    }
}
void title_screen(uint8_t random_mode) BANKED;
void main(void){
    uint8_t k;ENABLE_RAM;SWITCH_RAM(0);if(*RAM(uint32_t,0xBF00)!=0x51323046UL){memset(wins(),0,8);*RAM(uint32_t,0xBF00)=0x51323046UL;}
    tracked=NONE;random_mode=1;
    font_init();font_set(font_load(font_ibm));while(1){title_screen(random_mode);k=input();
        if(k&J_SELECT){random_mode^=1;continue;}
        if(k&J_START)game(0,1,(next_random()%N));
        else if(k&J_A)game(0,0,NONE);
        else if(k&J_B)credits();}
}
