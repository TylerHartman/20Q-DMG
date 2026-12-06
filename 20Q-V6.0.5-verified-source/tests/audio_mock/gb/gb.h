#include <stdint.h>
#define BANKED
#define DISPLAY_OFF ((void)0)
#define DISPLAY_ON ((void)0)
#define VBK_ATTRIBUTES 1
#define VBK_TILES 0
#define TIM_IFLAG 4
extern uint8_t TAC_REG, NR30_REG, KEY1_REG, NR33_REG, TIMA_REG, TMA_REG, IF_REG, IE_REG, NR52_REG, NR51_REG, NR50_REG, NR31_REG, NR32_REG, NR34_REG, BCPS_REG, BCPD_REG, VBK_REG;
#define disable_interrupts() ((void)0)
#define enable_interrupts() ((void)0)
