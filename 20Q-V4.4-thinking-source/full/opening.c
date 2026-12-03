#pragma bank 62
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint16_t q; int16_t yes,no,value;} Split;
#include "initial.h"
void line(uint8_t y,const char *s);
void page(const char *s);
uint8_t input(void);

uint8_t category_prompt(uint8_t selected, uint16_t target) BANKED {
    static const char *const labels[] = {"Animal","Vegetable","Mineral","Other","Unknown"};
    if(target < sizeof(masks)) {
        uint8_t mask=masks[target],best=0;
        selected=4;
        for(uint8_t i=0;i<4;i++){uint8_t v=(mask>>(2*i))&3;if((v&1)&&v>best){best=v;selected=i;}}
    }
    while (1) {
        page("Twenty questions");
        line(2,"Question 1");
        line(4,"Is it an...");
        for (uint8_t i=0; i<5; ++i) {
            gotoxy(0,8+i);
            putchar(i==selected ? '>' : ' ');
            printf("%s",labels[i]);
        }
        if(target < sizeof(masks)) {
            line(15,"Self-play:");line(16,labels[selected]);line(17,"B Stop Self-Play");
            for(uint8_t frame=0;frame<90;++frame){
                vsync();
                if(joypad() & J_B)return 5;
            }
            return selected;
        }
        line(15,"A Enter  B Back");
        line(16,"SELECT Brain");
        line(17,"START Menu");
        uint8_t k=input();
        if (k & J_SELECT) return 8 + selected;
        if (k & J_START) {
            page("Paused");line(5,"A Resume");line(7,"B Title");
            if(input() & J_B) return 5;
            continue;
        }
        if (k & J_A) return selected;
        if (k & J_B) return 5;
        if (k & J_DOWN) selected=(selected+1)%5;
        if (k & J_UP) selected=(selected+4)%5;
    }
}
void opening_list(uint8_t category, Split *dest) BANKED {
    memcpy(dest,opening[category],sizeof(opening[0]));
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
}
void credits(void) BANKED{
    uint8_t k;
    page("20Q Credits");line(2,"2026-12-02 Version 4.4");
    line(5,"20Q Creator");line(6,"Robin Burgener");
    line(9,"JavaScript Engine");line(10,"Jordan Scales");
    line(13,"DMG Port");line(14,"Tyler Hartman");
    line(17,"A/B Back");do{k=input();}while(!(k&(J_A|J_B)));
}

uint32_t *wins(void);
void decimal32(uint32_t v);
void stats(void) BANKED{uint32_t *v=wins();page("Lifetime record");gotoxy(0,4);line(4,"20Q Wins");gotoxy(0,5);decimal32(v[0]);
    gotoxy(0,9);line(9,"Player Wins");gotoxy(0,10);decimal32(v[1]);line(16,"B Back");input();}
void title_screen(uint8_t random_mode) BANKED{
    uint32_t *v=wins();page("20Q V4.4 / DMG");line(2,"3,083 objects");line(3,"365 questions");
    line(5,"20Q Wins");gotoxy(0,6);decimal32(v[0]);line(8,"Player Wins");gotoxy(0,9);decimal32(v[1]);
    line(12,"A Play     B Credits");
    line(14,random_mode?"SELECT Random":"SELECT Deterministic");
    line(16,"START Self-Play");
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
    while(1){
        uint16_t low=0,high=3083;
        while(low<high){
            uint16_t mid=(low+high)/2;
            if(compare_prefix(catalog_name(mid),query)<0)low=mid+1;
            else high=mid;
        }
        uint8_t found=low<3083 && compare_prefix(catalog_name(low),query)==0;
        page("Find an object");
        line(2,length>20?query+length-20:query);
        line(4,"Pick:");gotoxy(6,4);
        if(alphabet[pick]==' ')printf("Space");else putchar(alphabet[pick]);
        if(found)line(6,catalog_name(low));else line(6,"No match");
        line(11,"L/R Pick character");line(13,"A Add    B Erase");
        line(16,"START Browse match");
        uint8_t k=input();
        if((k&J_START) && found)return low;
        if(k&J_B){if(!length)return previous;query[--length]=0;}
        if((k&J_A) && length<sizeof(query)-1){query[length++]=alphabet[pick];query[length]=0;pick=0;}
        if(k&J_RIGHT)pick=(pick+1)%(sizeof(alphabet)-1);
        if(k&J_LEFT)pick=(pick+sizeof(alphabet)-2)%(sizeof(alphabet)-1);
    }
}

/* Stage edits until START so cancelling preserves the current round. */
uint8_t edit_replay(uint8_t *seq) BANKED {
    static const char codes[]="YNUPDSRWKITBrwc";
    static const char *const labels[]={"Yes","No","Unknown","Probably","Doubtful","Sometimes","Rarely","Usually","Depends","Irrelevant","Partly","Maybe","Right","Wrong","Close"};
    uint8_t len=0,sel=0;
    while(1){
        uint8_t answers=0;
        for(uint8_t i=0;i<len;++i)if(seq[i]<12)++answers;
        uint8_t last=len?seq[len-1]:0;
        uint8_t done=last==12 || (last>=12 && answers>=30);
        uint8_t base=(last<12 && answers>=20)?12:0,count=base?3:12;
        page("Enter replay code");line(2,"Use the web g= code");
        for(uint8_t i=0;i<len;++i){gotoxy(i%18,4+i/18);putchar(codes[seq[i]]);}
        if(!done){gotoxy(0,9);putchar(codes[base+sel]);gotoxy(3,9);printf("%s",labels[base+sel]);}
        line(12,"L/R Pick   A Add");line(14,"B Erase / leave");line(16,"START Play here");
        uint8_t k=input();
        if(k&J_START)return len;
        if(k&J_B){if(!len)return 255;--len;sel=0;continue;}
        if(done)continue;
        if(k&J_LEFT)sel=(sel+count-1)%count;
        if(k&J_RIGHT)sel=(sel+1)%count;
        if((k&J_A)&&len<41){seq[len++]=base+sel;sel=0;}
    }
}

/* PSP 0xe6d0: competitors contribute 1 or 2; double the signed
 * disagreement margin if the leader has a strong association. */
#ifndef RAM
#define RAM(type,addr) ((type *)(addr))
#endif
uint8_t rank_questions(Split *dest,const uint8_t *asked,uint8_t confirm,uint8_t noise,uint8_t pos) BANKED {
    static const uint8_t cycle[]={0,1,6,7,4,5,2,3};
    int16_t *yes_sum=RAM(int16_t,0xA000),*no_sum=RAM(int16_t,0xA300);
    uint8_t *leader_flags=RAM(uint8_t,0xA600);
    uint8_t k,j,f;uint16_t q;int16_t yes,no,value;
    for(k=0;k<6;k++)dest[k].value=-32767;
    for(q=0;q<365;q++){
        if(asked[q>>3]&(1<<(q&7)))continue;
        yes=yes_sum[q];no=no_sum[q];
        if(confirm){f=leader_flags[q];value=(f&1)?no-yes:yes-no;if(f&2)value*=2;}
        else value=yes<no?2*yes-no:2*no-yes;
        if(noise)value+=cycle[(q+pos+noise+3)&7];
        for(k=0;k<6;k++)if(value>dest[k].value){
            for(j=5;j>k;j--)dest[j]=dest[j-1];
            dest[k].q=q;dest[k].yes=yes;dest[k].no=no;dest[k].value=value;break;
        }
    }
    return confirm?dest[0].value>=0:dest[0].value> -1000;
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
