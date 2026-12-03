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
#define hist RAM(uint16_t,0xB840) /* RAM bank 2: 977 bins, after previous_rank */
#define SCORE_MAX 488
#define SCORE_BINS 977
#define rejected RAM(uint8_t,0xBC40)
#define bonuses RAM(uint16_t,0xA010)
#define previous_rank RAM(uint16_t,0xA000)
#define yes_sum RAM(int16_t,0xA000)
#define no_sum RAM(int16_t,0xA300)
#define rom_bank(b) (rROMB0=(uint8_t)(b))
typedef struct {uint16_t q; int16_t yes,no,value;} Split;
void credits(void) BANKED;
uint8_t category_prompt(uint8_t selected, uint16_t target) BANKED;
void category_score(uint8_t category,int16_t *scores,uint16_t *bonus) BANKED;
void opening_list(uint8_t category,Split *dest) BANKED;
static uint8_t category, has_category;
typedef struct {uint16_t id; uint8_t action;} Event;
enum {RIGHT=12, WRONG, CLOSE};
enum {ASK, GUESS, WON, STUMPED};
static const char *const names[]={"Yes","No","Unknown","Probably","Doubtful","Sometimes","Rarely","Usually","Depends","Irrelevant","Partly","Maybe","Right","Wrong","Close"};
static const uint8_t side[]={1,0,1,1,0,1,0,1,0,0,1,1};
static const uint8_t reward[]={4,4,0,3,3,2,4,4,2,1,2,1};
static const uint8_t cost[]={4,4,0,1,1,0,2,2,0,0,0,0};
static int16_t scores[N],weights[20];
static uint16_t group[20],inplay,ranked,tracked;
static uint8_t active,asked[46],turn,phase,pos,length,recorded,practice;
static Event logbook[42];
static Split shortlist[6];
static char buf[96];
static uint16_t demo_seed;
static uint8_t random_mode, opening_pick;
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
    const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(t%80u)*183u+(q>>1));
    rom_bank(1+t/80u);return (*p>>(4*(q&1)))&15;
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
    if(dir>0){turn++;asked[q>>3]|=mask;}else{turn--;asked[q>>3]&=~mask;}
    int16_t delta[16];int8_t gain[16];
    /* Scores in half-point units: raw 0,1,2,4 give 0,1,2,4 units. */
    for(t=0;t<16;t++){uint8_t strength=t&7;
        int8_t g=((t>>3)==side[a])?reward[a]*strength:0;
        int8_t d=((t>>3)==side[a])?g:-(int8_t)(cost[a]*strength);
        gain[t]=g*dir;delta[t]=d*dir;}
    const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(q%10u)*1542u);
    rom_bank(64+q/10u);SWITCH_RAM(0);
    uint8_t bits=0,f;
    for(t=0;t<N;t++){if(!(t&1))bits=*p++;f=bits&15;bits>>=4;scores[t]+=delta[f];bonuses[t]+=gain[f];}
}
static void rank_all(void){
    uint16_t t,i,n=0;int16_t bin,drop,keep,best;
    SWITCH_RAM(2);memset(hist,0,SCORE_BINS*2);inplay=0;
    for(t=0;t<N;t++){SWITCH_RAM(1);if(!is_rejected(t)){SWITCH_RAM(2);hist[SCORE_MAX+scores[t]]++;if(scores[t]>=0)inplay++;}}
    SWITCH_RAM(2);for(bin=SCORE_BINS-1;bin>=0;bin--){i=hist[bin];hist[bin]=n;n+=i;}
    ranked=n;
    for(t=0;t<N;t++){SWITCH_RAM(1);if(!is_rejected(t)){SWITCH_RAM(2);i=hist[SCORE_MAX+scores[t]]++;SWITCH_RAM(1);order[i]=t;}}
    SWITCH_RAM(1);best=scores[order[0]];drop=best/3;keep=best-drop-64-(turn==19?32:0);if(keep<0)keep=0;
    active=0;
    for(i=0;i<20;i++){t=order[i];if(scores[t]<0 || scores[t]-drop<=keep)break;
        group[i]=t;weights[i]=scores[t]-drop;active++;}
    if(!active){active=20;for(i=0;i<20;i++){group[i]=order[i];weights[i]=scores[group[i]];}}
}
/* Preserve old 1:3 weak/strong split, inserting half-weight and zero. */
static int16_t split_weight(int16_t w,uint8_t f){
    switch(f&7){case 0:return 0;case 1:return w/2;case 2:return w;default:return w*3;}
}
static int16_t split_score(int16_t yes,int16_t no){
    int32_t v=yes<no?2L*yes-no:2L*no-yes;
    if(v<-32766L)return -32766;
    if(v>32767L)return 32767;
    return (int16_t)v;
}
static void question_split(uint16_t q){
    uint8_t k,f;uint16_t t;int16_t yes=0,no=0,w;
    for(k=0;k<active;k++){t=group[k];f=flag(t,q);w=split_weight(weights[k],f);if(f&8)yes+=w;else no+=w;}
    shortlist[0].q=q;shortlist[0].yes=yes;shortlist[0].no=no;shortlist[0].value=split_score(yes,no);
}
static void randomize_question(void){
    uint16_t q=((uint16_t)DIV_REG<<8)^LY_REG;
    if(phase!=ASK)return;
    q%=Q;while(asked[q>>3]&(1<<(q&7)))q=(q+1)%Q;
    question_split(q);
}
static void choose(void){
    uint8_t k,j;uint16_t q,t;int16_t yes,no,value,w;uint8_t bits=0,f;
    if(!pos){
        opening_list(category,shortlist);
        if(opening_pick){
            Split first=shortlist[0];
            shortlist[0]=shortlist[opening_pick];shortlist[opening_pick]=first;
        }
        return;
    }
    SWITCH_RAM(3);memset(yes_sum,0,Q*2);memset(no_sum,0,Q*2);
    for(k=0;k<active;k++){t=group[k];rom_bank(1+t/80u);
        const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(t%80u)*183u);
        int16_t weak=weights[k]/2,normal=weights[k],strong=normal*3;
        for(q=0;q<Q;q++){if(!(q&1))bits=*p++;f=bits&15;bits>>=4;
            w=(f&7)==0?0:(f&7)==1?weak:(f&7)==2?normal:strong;
            if(f&8)yes_sum[q]+=w;else no_sum[q]+=w;}}
    for(k=0;k<6;k++)shortlist[k].value=-32767;
    for(q=0;q<Q;q++){if(asked[q>>3]&(1<<(q&7)))continue;
        yes=yes_sum[q];no=no_sum[q];value=split_score(yes,no);
        for(k=0;k<6;k++)if(value>shortlist[k].value){
            for(j=5;j>k;j--)shortlist[j]=shortlist[j-1];
            shortlist[k].q=q;shortlist[k].yes=yes;shortlist[k].no=no;shortlist[k].value=value;break;}}
}
static void refresh(void){
    uint8_t last=pos?logbook[pos-1].action:0;
    phase=(pos && last==RIGHT)?WON:(last>=12 && turn>=30)?STUMPED:
        (last<12 && turn>=20)?GUESS:ASK;
    rank_all();if(phase==ASK){choose();if(pos<length && logbook[pos].action<12)question_split(logbook[pos].id);}
}
static void step(uint8_t action,uint8_t preview){
    Event e;e.id=(action<12)?shortlist[0].q:at(0);e.action=action;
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
    if(!(f&7))return 2;
    if(f&8)return (f&7)>=4?0:((f&7)==2?3:11);
    return (f&7)>=4?1:((f&7)==2?4:9);
}
static void newgame(void){
    category=4;has_category=0;opening_pick=0;
    memset(scores,0,sizeof(scores));memset(asked,0,sizeof(asked));SWITCH_RAM(0);memset(bonuses,0,N*2);
    SWITCH_RAM(1);memset(rejected,0,(N+7)/8);turn=pos=length=recorded=practice=0;tracked=NONE;refresh();
}
uint32_t *wins(void){SWITCH_RAM(0);return RAM(uint32_t,0xBF04);}
static void record(void){if(!recorded && !practice){uint8_t player=(phase==STUMPED||turn>20);
    uint32_t*p=wins();if(p[player]!=0xffffffffUL)p[player]++;recorded=1;}}
void decimal32(uint32_t v){char d[10];uint8_t i=0;do{d[i++]='0'+(v%10);v/=10;}while(v);while(i)putchar(d[--i]);}
static void stats(void){uint32_t *v=wins();page("Lifetime record");gotoxy(0,4);line(4,"20Q Wins");gotoxy(0,5);decimal32(v[0]);
    gotoxy(0,9);line(9,"Player Wins");gotoxy(0,10);decimal32(v[1]);line(16,"B Back");input();}
static void details(uint16_t t){
    uint16_t i,b;page("Target detail");words(2,t);
    for(i=0;i<ranked && at(i)!=t;i++);
    gotoxy(0,6);if(i==ranked)printf("Rejected");else printf("Rank %u / %u",i+1,ranked);
    SWITCH_RAM(0);b=bonuses[t];gotoxy(0,8);printf("Bonus %u\nPenalty %u\nScore %d",(unsigned)b,(unsigned)(b-scores[t]),scores[t]);
    if(phase==ASK){uint8_t f=flag(t,shortlist[0].q);gotoxy(0,12);printf("Weight: %s %u",f&8?"Yes":"No",(unsigned)(f&7));}
    line(14,"Scores in half-units");line(15,"A Track  B Back");if(input()&J_A)tracked=t;
}
static void ranks(void){
    uint16_t index=0,i,t;uint8_t k;
    if(pos){Event e=logbook[pos-1];apply(e,-1);rank_all();snapshot();apply(e,1);rank_all();}
    else snapshot();
    while(1){page("Live ranking");gotoxy(0,2);printf("%u in play",inplay);
        for(i=0;i<5 && index+i<ranked;i++){t=at(index+i);phrase(t);buf[14]=0;gotoxy(0,4+i*2);printf("%u %s",index+i+1,buf);}
        t=at(index);SWITCH_RAM(2);gotoxy(0,14);printf("Move %d Score %d",(int)(previous_rank[t]-index),scores[t]);
        line(16,"A Detail  B Back");k=input();if(k&J_B)return;if(k&J_A)details(t);
        if(k&J_DOWN && index+1<ranked)index++;if(k&J_UP && index)index--;
        if(k&J_RIGHT)index=index+15<ranked?index+15:ranked-1;if(k&J_LEFT)index=index>15?index-15:0;}
}
static void map_view(uint16_t q,uint8_t mode);
static void candidates(void){
    uint8_t i=0,k;while(1){page("Question shortlist");gotoxy(0,2);printf("%u / 6",(unsigned)i+1);words(4,N+shortlist[i].q);
        gotoxy(0,9);printf("Yes %d\nNo  %d\nSplit score %d",shortlist[i].yes,shortlist[i].no,shortlist[i].value);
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
            if(mode){uint8_t f=flag(t,q);v=(f&8)?((f&7)>=4?3:2):((f&7)>=4?0:1);}
            else {SWITCH_RAM(1);v=is_rejected(t)?0:(scores[t]>=0?2:1);SWITCH_RAM(3);}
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
    page("V3 replay sequence");line(2,"Answer sequence only");line(3,"V2/web may differ.");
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
    static const char *const items[]={"Live ranking","Look ahead","Question shortlist","Brain map","Target catalog","Tracked object","Round timeline","Lifetime record","Import replay","Randomize question"};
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
    category=selected;has_category=1;turn=1;
    SWITCH_RAM(0);category_score(category,scores,bonuses);
    opening_pick=shuffle?1+random_opening(5):(random_mode?random_opening(6):0);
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
            record();page(phase==WON&&turn<=20?"20Q Wins":"Player Wins");gotoxy(0,3);printf("%u questions",(unsigned)turn);
            if(phase==WON)words(6,logbook[pos-1].id);else line(6,"You stumped it.");
            line(12,"SELECT Inspect");line(14,"A New round");line(16,"B Title");k=input();if(k&J_B)return;if(k&J_A){if(!start_round(0,NONE))return;}if(k&J_SELECT)brain(0);sel=0;continue;}
        n=phase==GUESS?3:12;if(sel>=n)sel=0;
        page(phase==GUESS?"My guess":"Twenty questions");gotoxy(0,2);printf("%s %u",phase==GUESS?"After question":"Question",(unsigned)(turn+(phase==ASK)));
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
