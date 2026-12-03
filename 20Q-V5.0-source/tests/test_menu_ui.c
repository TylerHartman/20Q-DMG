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
_Alignas(16) uint8_t ram[4][8192];
static char screen[18][20];
static unsigned clears,writes,x,y,read_count,key_count,checks;
static uint8_t keys[100];
static void (*on_press)(unsigned);
uint8_t random_byte(void){return 73;}
void cls(void){memset(screen,' ',sizeof(screen));clears++;x=y=0;}
void gotoxy(uint8_t xx,uint8_t yy){x=xx;y=yy;}
int pc_putchar(int ch){if(ch=='\n'){x=0;y++;return ch;}if(y<18 && x<20){screen[y][x]=ch;writes++;}if(++x==20){x=0;y++;}return ch;}
int pc_printf(const char*f,...){char text[256];va_list ap;va_start(ap,f);int n=vsnprintf(text,sizeof(text),f,ap);va_end(ap);for(char*p=text;*p;p++)pc_putchar(*p);return n;}
uint8_t joypad(void){unsigned n=read_count++;if(!(n&1))return 0;unsigned i=n/2;assert(i<key_count);if(on_press)on_press(i);return keys[i];}
void vsync(void){}
void set_bkg_data(uint8_t s,uint8_t n,const uint8_t*d){(void)s;(void)n;(void)d;}
void set_bkg_tiles(uint8_t xx,uint8_t yy,uint8_t w,uint8_t h,const uint8_t*d){for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++)if(yy+j<18&&xx+i<20){uint8_t c=*d++;screen[yy+j][xx+i]=c?c:' ';writes++;}}
void save_stats(void){}
static void init(const uint8_t*k,unsigned n,void(*check)(unsigned)){memcpy(keys,k,n);key_count=n;clears=writes=read_count=0;on_press=check;memset(screen,' ',sizeof(screen));}
static void expect(unsigned row,const char*s){size_t n=strlen(s);assert(n<=20);assert(!memcmp(screen[row],s,n));for(;n<20;n++)assert(screen[row][n]==' ');checks++;}
static unsigned initial;
static void brain_checks(unsigned i){assert(clears==1);if(i==0){initial=writes;expect(2,">Live ranking");}if(i==1){assert(writes==initial+2);expect(2," Live ranking");expect(10,">Randomize question");}if(i==2){assert(writes==initial+4);expect(10," Randomize question");expect(2,">Live ranking");}if(i==3){assert(writes==initial+4);expect(2,">Live ranking");}}
static void title_checks(unsigned i){assert(clears==1);if(i==0){initial=writes;expect(14,"SELECT Random");expect(17,"L/R Music On");}if(i==1){assert(writes==initial+20);expect(14,"SELECT Deterministic");}if(i==2){assert(writes==initial+40);expect(17,"L/R Music Off");}if(i==3){assert(writes==initial+60);expect(17,"L/R Music On");}if(i==4){assert(writes==initial+60);expect(12,"A Play     B Credits");}}
static void cat_checks(unsigned i){assert(clears==1);if(i==0){initial=writes;expect(8,">Animal");}if(i==1){assert(writes==initial+2);expect(8," Animal");expect(12,">Unknown");}if(i==2){assert(writes==initial+4);expect(12," Unknown");expect(8,">Animal");}}
static void list_checks(unsigned i){assert(clears==1);expect(0,"Object catalog");expect(10,"START Find by name");if(i==0){initial=writes;expect(2,"1 / 3083");}if(i==1){assert(writes==initial+120);expect(2,"2 / 3083");}if(i==2){assert(writes==initial+120);expect(2,"2 / 3083");}}
static void shortlist_checks(unsigned i){assert(clears==1);expect(0,"Question shortlist");expect(15,"A Split map");if(i==0)expect(2,"1 / 6");if(i==1)expect(2,"2 / 6");if(i==2)expect(2,"1 / 6");}
static void search_checks(unsigned i){assert(clears==1);expect(0,"Find an object");if(i==0){initial=writes;assert(screen[4][6]=='a');}if(i==1){assert(writes==initial+5);assert(screen[4][6]=='b');}if(i==2){assert(writes==initial+10);assert(screen[4][6]=='a');}if(i==3){expect(2,"a");}if(i==4)expect(2,"");}
static void rank_checks(unsigned i){assert(clears==1);expect(0,"Live ranking");expect(16,"A Detail  B Back");assert(screen[4][0]==(i? '2':'1'));}
static void timeline_checks(unsigned i){assert(clears==1);expect(0,"Round timeline");expect(15,"L/R Rewind / redo");expect(2,i==1?"Event 0 of 1":"Event 1 of 1");if(i==1)expect(8,"");else expect(8,"Yes");}
static void preview_checks(unsigned i){assert(clears==1);expect(0,"Look ahead");expect(16,"L/R Try  A Commit");expect(2,i==1?"Vegetable":"Animal");}
static void ahead_checks(unsigned i){assert(clears==1);expect(0,"Look ahead");expect(16,"L/R Try  A Commit");expect(2,i==1?"No":"Yes");}
static void map_checks(unsigned i){assert(clears==1);expect(0,"Map / contenders");expect(17,"A View   B Back");if(i==0)initial=writes;else assert(writes==initial);}
int main(void){
    init((uint8_t[]){J_UP,J_DOWN,J_LEFT,J_A},4,brain_checks);assert(brain_pick(0)==0);
    uint8_t random=1;init((uint8_t[]){J_SELECT,J_RIGHT,J_LEFT,J_UP,J_A},5,title_checks);assert(title_input(&random)==J_A&&random==0);
    init((uint8_t[]){J_UP,J_DOWN,J_A},3,cat_checks);assert(category_prompt(0,NONE)==0);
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
    printf("PASS: %u screen-content checks, title mode/music row updates, brain/category two-character cursor, catalog/shortlist paging, search picker, rank/timeline/ahead/map screens, and padded/wrapped text.\n",checks);
    return 0;
}
