#ifndef PC_PLATFORM_H
#define PC_PLATFORM_H
#include <stdint.h>
#include <stddef.h>
#define sfx_play(x) ((void)0)
#define NONBANKED
#define BANKED
#define J_A 1
#define J_B 2
#define J_SELECT 4
#define J_START 8
#define J_RIGHT 16
#define J_LEFT 32
#define J_UP 64
#define J_DOWN 128
#define ENABLE_RAM ((void)0)
#define SWITCH_RAM(b) (ram_bank=(b))
#define font_init() ((void)0)
#define font_set(x) ((void)0)
extern uint8_t ram_bank, BGP_REG;
extern uint8_t ram[4][8192];
extern const uint8_t bank_data[];
#define ROM(b,off) (bank_data+((size_t)(b)-1)*16384+(off))
#define RAM(type,addr) ((type *)(ram[ram_bank]+((addr)-0xA000)))
uint8_t random_byte(void);
#define DIV_REG random_byte()
#define LY_REG random_byte()
void cls(void);
void gotoxy(uint8_t x,uint8_t y);
int pc_putchar(int ch);
int pc_printf(const char *fmt,...);
#define putchar pc_putchar
#define printf pc_printf
uint8_t joypad(void);
uint8_t pc_wait_input(void);
void pc_hit(int x,int y,int width,uint8_t key,int choice);
void pc_wheel(uint8_t up,uint8_t down);
int pc_choice(void);
void pc_text_mode(int enabled);
int pc_take_char(void);
int pc_escape(void);
void vsync(void);
void set_bkg_data(uint8_t start,uint8_t n,const uint8_t *data);
void set_bkg_tiles(uint8_t x,uint8_t y,uint8_t w,uint8_t h,const uint8_t *data);
void save_stats(void);
void game_main(void);
#endif
