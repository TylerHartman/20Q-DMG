#pragma bank 62
#include <gb/gb.h>
#include <gbdk/console.h>
#include <gbdk/font.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint16_t q; int16_t yes,no,value;} Split;
#include "initial.h"
#include "pcm.h"
#ifndef RAM
#define RAM(type,addr) ((type *)(addr))
#endif
extern uint8_t gbc_mode;
uint8_t category_lock;
void line(uint8_t y,const char *s);
void page(const char *s);
uint8_t input(void);
void write_words(uint8_t y,char *buf) BANKED {
    char*p,*end;uint8_t col=0;
    p=buf;gotoxy(0,y);
    while(*p){while(*p==' ')p++;end=p;while(*end && *end!=' ')end++;
        if(col && col+1+(end-p)>20){gotoxy(0,++y);col=0;}
        if(col){putchar(' ');col++;}
        while(p!=end){putchar(*p++);col++;}
    }
}
void cursor_move(uint8_t old,uint8_t sel) BANKED {
    if(old==sel)return;
    gotoxy(old<6?0:(old==9?9:10),8+old%6);putchar(' ');
    gotoxy(sel<6?0:(sel==9?9:10),8+sel%6);putchar('>');
}

/* Update a whole text field in one pass, never blanking it first.
 * font_init/font_load(font_ibm) loads the first font at tile 0. */
void row_text(uint8_t y,const char *s) BANKED {
    uint8_t tiles[20],i=0;
    while(i<20 && *s){uint8_t c=(uint8_t)*s++;tiles[i++]=c<128?font_ibm[2+c]:0;}
    while(i<20)tiles[i++]=0;
    set_bkg_tiles(0,y,20,1,tiles);
}
/* Bank 62 owns the marquee. Read the string through fixed code so the
 * timer can borrow and restore the active ROM bank at any instruction. */
static void copy_quip(uint8_t bank,uint16_t slot,char *dst) NONBANKED {
#ifdef __SDCC
    uint8_t saved=CURRENT_BANK;
    SWITCH_ROM(bank);
    const uint8_t *base=(const uint8_t *)0x4000;
#else
    const uint8_t *base=ROM(bank,0);
#endif
    const uint8_t *entry=base+2*slot;
    uint16_t offset=entry[0]|((uint16_t)entry[1]<<8);
    strcpy(dst,(const char *)base+offset);
#ifdef __SDCC
    SWITCH_ROM(saved);
#endif
}
uint8_t quip_active;
static uint16_t quip_seed;
static uint8_t starts[5], strides[5];
static uint8_t strip[63],period,scroll_pos,scroll_delay;
void quip_round(void) BANKED {
    static const uint8_t steps[]={7,11,13,17,19,23,29,31};
    quip_seed^=((uint16_t)DIV_REG<<8)|LY_REG;
    for(uint8_t i=0;i<5;i++){
        quip_seed=quip_seed*25173u+13849u;
        starts[i]=(quip_seed>>8)%200;
        strides[i]=steps[(quip_seed>>5)&7];
    }
}
static void show_quip(uint8_t number,uint8_t event){
    char text[41];
    uint8_t pool=number>20?4:(number-1)/5;
    uint16_t index=200u*pool+(starts[pool]+(uint16_t)event*strides[pool])%200;
    uint8_t bank=index<500?57:58;
    copy_quip(bank,index<500?index:index-500,text);
    uint8_t len=(uint8_t)strlen(text);
    period=(len<20?20:len)+3;
    for(uint8_t i=0;i<period;i++){
        uint8_t c=i<len?(uint8_t)text[i]:' ';
        strip[i]=font_ibm[2+c];
    }
    memcpy(strip+period,strip,19);
    scroll_pos=0;scroll_delay=14;quip_active=1;
    set_bkg_tiles(0,0,20,1,strip);
}
void question_heading(uint8_t guess,uint8_t number,uint8_t event) BANKED {
    if(guess)page("My guess");
    else {page("");show_quip(number,event);}
    gotoxy(0,2);
    printf("%s %u",guess?"After question":"Question",(unsigned)number);
}
#ifdef __SDCC
extern volatile uint8_t pcm_no_vram;
#define IDLE_AUDIO(value) (pcm_no_vram=(value))
#else
#define IDLE_AUDIO(value) ((void)0)
#endif
static void wait_frame(void){
    IDLE_AUDIO(1);vsync();IDLE_AUDIO(0);
    if(quip_active && !--scroll_delay){
        if(++scroll_pos==period)scroll_pos=0;
        set_bkg_tiles(0,0,20,1,strip+scroll_pos);
        scroll_delay=14;
    }
}
uint8_t screen_input(void) BANKED {
    uint8_t k;
    while(joypad())wait_frame();
    while(!(k=joypad()))wait_frame();
    sfx_play((k&(J_A|J_B|J_START|J_SELECT))?SFX_SELECT:SFX_MOVE);
    return k;
}
/* Keep the self-play response visible, then display the thinking state before inference. */
uint8_t selfplay_wait(void) BANKED {
    for(uint8_t frame=0;frame<45;frame++){wait_frame();if(joypad()&J_B)return 0;}
    sfx_play(SFX_SELECT);row_text(15,"Thinking...");vsync();return 1;
}
/* Word-wrap a changing field and overwrite its trailing rows with spaces. */
void text_block(uint8_t y,uint8_t rows,const char *s) BANKED {
    char row[21];uint8_t n=0;
    while(rows){
        while(*s==' ')++s;
        if(*s){const char *end=s;while(*end && *end!=' ')++end;
            uint8_t len=(uint8_t)(end-s);
            if(n && n+1+len>20){row[n]=0;row_text(y++,row);--rows;n=0;continue;}
            if(n)row[n++]=' ';
            while(s<end && n<20)row[n++]=*s++;
            if(*s && *s!=' '){row[n]=0;row_text(y++,row);--rows;n=0;}
            continue;
        }
        row[n]=0;row_text(y++,row);--rows;n=0;
    }
}
/* Brain menu is static until a child screen opens. */
uint8_t brain_pick(uint8_t i) BANKED {
    static const char *const items[]={"Live ranking","Look ahead","Question shortlist","Brain map","Target catalog","Tracked object","Round timeline","Lifetime record","Randomize question"};
    page("Brain");
    for(uint8_t n=0;n<9;n++){gotoxy(0,n+2);putchar(n==i?'>':' ');printf("%s",items[n]);}
    line(16,"A Open   B Play");
    for(;;){uint8_t k=input(),old=i;
        if(k&J_B)return 255;
        if(k&J_UP)i=(i+8)%9;
        if(k&J_DOWN)i=(i+1)%9;
        if(k&J_A)return i;
        if(old!=i){gotoxy(0,old+2);putchar(' ');gotoxy(0,i+2);putchar('>');}
    }
}

static uint8_t primary_category(uint8_t mask){
    uint8_t best=0,selected=4;
    for(uint8_t i=0;i<4;i++){uint8_t v=(mask>>(2*i))&3;if((v&1)&&v>best){best=v;selected=i;}}
    return selected;
}
uint8_t category_prompt(uint8_t selected, uint16_t target) BANKED {
    static const char *const labels[] = {"Animal","Vegetable","Mineral","Other","Unknown"};
    if(target < sizeof(masks)) {
        selected=primary_category(masks[target]);
    }
    uint8_t last_category=selected;
    while (1) {
        question_heading(0,1,0);
        line(4,"Is it an...");
        for (uint8_t i=0; i<5; ++i) {
            gotoxy(0,8+i);
            putchar(i==selected ? '>' : ' ');
            printf("%s",labels[i]);
        }
        if(target < sizeof(masks)) {
            line(15,"Self-play:");gotoxy(11,15);printf("%s",labels[selected]);line(16,"B Stop Self-Play");
            for(uint8_t frame=0;frame<90;++frame){
                wait_frame();
                if(joypad() & J_B)return 5;
            }
            sfx_play(SFX_SELECT);return selected;
        }
        row_text(13,category_lock?" Category Lock: ON":" Category Lock: OFF");
        if(selected==5){gotoxy(0,13);putchar('>');}
        line(15,"A Enter  B Back");
        line(16,"SELECT Brain");
        line(17,"START Menu");
        for(;;){
        uint8_t k=input(),old=selected;
        if (k & J_SELECT) return 8 + last_category;
        if (k & J_START) {
            page("Paused");line(5,"A Resume");line(7,"B Title");
            do{k=input();}while(!(k&(J_A|J_B)));if(k & J_B) return 5;
            break;
        }
        if (k & J_A) {
            if(selected!=5)return selected;
            category_lock^=1;
            row_text(13,category_lock?">Category Lock: ON":">Category Lock: OFF");
            continue;
        }
        if (k & J_B) return 5;
        if (k & J_DOWN) selected=(selected+1)%6;
        if (k & J_UP) selected=(selected+5)%6;
        if(selected<5)last_category=selected;
        if(old!=selected)cursor_move(old,selected);
        }
    }
}
void opening_list(uint8_t category,uint8_t phase, Split *dest) BANKED {
    memcpy(dest,(category_lock && category<4)?locked_opening[phase][category]:opening[phase][category],sizeof(opening[0][0]));
}
void category_score(uint8_t category,int16_t *scores,uint16_t *bonus) BANKED {
    if(category>=4)return;
    for(uint16_t t=0;t<sizeof(masks);++t) {
        uint8_t f=masks[t],b=0,p=0;
        for(uint8_t j=0;j<4;j++,f>>=2){
            uint8_t m=(f&2)?2:1;
            if((f&1)==(j==category))b+=3*m;else p+=m;
        }
        scores[t]=(int16_t)b-p;bonus[t]=b;
    }
    if(category_lock){
        SWITCH_RAM(1);
        uint8_t *excluded=RAM(uint8_t,0xBCC0);
        for(uint16_t t=0;t<sizeof(masks);++t)
            if(primary_category(masks[t])!=category)excluded[t>>3]|=1<<(t&7);
        SWITCH_RAM(0);
    }
}
void map_draw(const uint8_t *pixels,uint8_t mode) BANKED {
    uint8_t x,y,v;
    static const char *const split_key[]={"Strong no","Weak no","Weak yes","Strong yes"};
    static const char *const rank_key[]={"Rejected","Ruled out","In play","Lead/track"};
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
}

void credits(void) BANKED{
    uint8_t k;
    page("20Q Credits");line(2,"Dec 3 2026  V6.0.4");
    line(5,"20Q Creator");line(6,"Robin Burgener");
    line(9,"JavaScript Engine");line(10,"Jordan Scales");
    line(13,gbc_mode?"GBC Port":"DMG Port");line(14,"Tyler Hartman");
    line(17,"A/B Back");do{k=input();}while(!(k&(J_A|J_B)));
}

uint32_t *wins(void);
void decimal32(uint32_t v){char d[10];uint8_t i=0;do{d[i++]='0'+(v%10);v/=10;}while(v);while(i)putchar(d[--i]);}
void stats(void) BANKED{uint32_t *v=wins();page("Lifetime record");gotoxy(0,4);line(4,"20Q Wins");gotoxy(0,5);decimal32(v[0]);
    gotoxy(0,9);line(9,"Player Wins");gotoxy(0,10);decimal32(v[1]);line(16,"B Back");input();}
uint8_t title_input(uint8_t *random_mode) BANKED{
    uint32_t *v=wins();page(gbc_mode?"20Q V6.0.4 / GBC":"20Q V6.0.4 / DMG");line(2,"3,083 objects");line(3,"365 questions");line(4,"1,000 quips");
    line(6,"20Q Wins");gotoxy(0,7);decimal32(v[0]);line(9,"Player Wins");gotoxy(0,10);decimal32(v[1]);
    line(12,"A Play     B Credits");
    line(14,*random_mode?"SELECT Random":"SELECT Deterministic");
    line(16,"START Self-Play");
    line(17,pcm_mode?"L/R Music On":"L/R Music Off");
    for(;;){uint8_t k=input();
        if(k&(J_LEFT|J_RIGHT)){pcm_toggle(k&J_RIGHT);row_text(17,pcm_mode?"L/R Music On":"L/R Music Off");continue;}
        if(k&J_SELECT){*random_mode^=1;row_text(14,*random_mode?"SELECT Random":"SELECT Deterministic");continue;}
        if(k&(J_START|J_A|J_B))return k;
    }
}

char *catalog_name(uint16_t index);
static char lower(char ch){return ch>='A' && ch<='Z' ? ch+32 : ch;}
static int8_t compare_prefix(char *name,const char *query){
    for(char *p=name;*p;++p)*p=lower(*p);
    if(!strncmp(name,"the ",4))name+=4;
    else if(!strncmp(name,"an ",3))name+=3;
    else if(!strncmp(name,"a ",2))name+=2;
    while(*query && *name==*query){++query;++name;}
    return !*query?0:(*name<*query?-1:1);
}
uint16_t search_prefix(uint16_t previous) BANKED {
    static const char alphabet[]="abcdefghijklmnopqrstuvwxyz 0123456789'(),-./";
    char query[96]={0};
    uint8_t length=0,pick=0;
    uint16_t low=0,high;uint8_t found=0,dirty=1;
    page("Find an object");line(4,"Pick:");line(11,"L/R Pick character");
    line(13,"A Add    B Erase");line(16,"START Browse match");
    while(1){
        if(dirty){
            low=0;high=3083;
            while(low<high){uint16_t mid=(low+high)/2;
                if(compare_prefix(catalog_name(mid),query)<0)low=mid+1;else high=mid;}
            found=low<3083 && compare_prefix(catalog_name(low),query)==0;
            row_text(2,length>20?query+length-20:query);
            if(found)text_block(6,4,catalog_name(low));else text_block(6,4,"No match");dirty=0;
        }
        gotoxy(6,4);
        if(alphabet[pick]==' ')printf("Space");else {putchar(alphabet[pick]);printf("    ");}
        uint8_t k;
        do{k=input();}while(!(k&(J_START|J_B|J_A|J_RIGHT|J_LEFT)) || ((k&J_START)&&!found && !(k&(J_B|J_A|J_RIGHT|J_LEFT))));
        if((k&J_START) && found)return low;
        if(k&J_B){if(!length)return previous;query[--length]=0;dirty=1;}
        if((k&J_A) && length<sizeof(query)-1){query[length++]=alphabet[pick];query[length]=0;pick=0;dirty=1;}
        if(k&J_RIGHT)pick=(pick+1)%(sizeof(alphabet)-1);
        if(k&J_LEFT)pick=(pick+sizeof(alphabet)-2)%(sizeof(alphabet)-1);
    }
}

#ifndef RAM
#define RAM(type,addr) ((type *)(addr))
#endif
uint8_t rank_questions(Split *dest,const uint8_t *asked,uint8_t noise,uint8_t pos) BANKED {
    static const uint8_t cycle[]={0,1,6,7,4,5,2,3};
    int16_t *yes_sum=RAM(int16_t,0xA000),*no_sum=RAM(int16_t,0xA300);
    uint8_t k,j;uint16_t q;int16_t yes,no,value;
    for(k=0;k<6;k++)dest[k].value=-32767;
    for(q=0;q<365;q++){
        if(asked[q>>3]&(1<<(q&7)))continue;
        yes=yes_sum[q];no=no_sum[q];
        value=yes<no?2*yes-no:2*no-yes;
        if(noise)value+=cycle[(q+pos+noise+3)&7];
        for(k=0;k<6;k++)if(value>dest[k].value){
            for(j=5;j>k;j--)dest[j]=dest[j-1];
            dest[k].q=q;dest[k].yes=yes;dest[k].no=no;dest[k].value=value;break;
        }
    }
    return dest[0].value> -1000;
}

/* Round-local reproducible approximation of native random fallback. */
void fallback_questions(Split *dest,const uint8_t *asked,uint16_t seed) BANKED {
    uint8_t k,j;uint16_t q;
    for(k=0;k<6;k++){
        seed=(uint16_t)(seed*25173u+13849u);q=seed%365u;
        for(;;){
            for(j=0;j<k;j++)if(dest[j].q==q)break;
            if(j==k && !(asked[q>>3]&(1<<(q&7))))break;
            if(++q==365)q=0;
        }
        dest[k].q=q;dest[k].yes=dest[k].no=dest[k].value=0;
    }
}
