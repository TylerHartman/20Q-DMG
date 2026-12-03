from pathlib import Path
p=Path(__file__).resolve().parent
s=(p.parent/'full/main.c').read_text()
s=s.replace('#include <gb/gb.h>\n#include <gbdk/console.h>\n#include <gbdk/font.h>','#include <stdio.h>\n#include "platform.h"')
s=s.replace('#define RAM(type,addr) ((type *)(addr))\n','').replace('#define rom_bank(b) (rROMB0=(uint8_t)(b))\n','')
s=s.replace('const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+3u*id);','const uint8_t*p=ROM(45,3u*id);')
s=s.replace('rom_bank(45);b=*p++;address=p[0]|((uint16_t)p[1]<<8);rom_bank(b);','b=*p++;address=p[0]|((uint16_t)p[1]<<8);')
s=s.replace('strncpy(buf,(const char*)address,','strncpy(buf,(const char*)ROM(b,address-0x4000),')
s=s.replace('const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(t%128u)*92u+(q>>2));\n    rom_bank(20+(t>>7));','const uint8_t*p=ROM(20+(t>>7),(t%128u)*92u+(q>>2));\n    ')
s=s.replace('const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(q%20u)*771u);\n    rom_bank(1+q/20u);','const uint8_t*p=ROM(1+q/20u,(q%20u)*771u);\n    ')
s=s.replace('t=group[k];rom_bank(20+(t>>7));\n            const volatile uint8_t*p=(const volatile uint8_t*)(0x4000u+(t&127)*92u);','t=group[k];\n        const uint8_t*p=ROM(20+(t>>7),(t&127)*92u);')
s=s.replace('uint8_t *pixels=RAM(uint8_t,0xA000),','uint8_t *pixels=ram[3],')
s=s.replace('rom_bank(55);const volatile uint8_t*p=(const volatile uint8_t*)(0x4000+2*t);','const uint8_t*p=ROM(55,2*t);')
s=s.replace('rom_bank(56);return ((const uint16_t*)0x4000)[i];','const uint8_t *p=ROM(56,2*i);return p[0]|((uint16_t)p[1]<<8);')
s=s.replace('    rom_bank(62);\n','').replace('void main(void)','void game_main(void)')
assert 'rom_bank' not in s and '(0x4000' not in s
(p/'game.c').write_text(s)
s=(p.parent/'full/opening.c').read_text().replace('#pragma bank 62\n#include <gb/gb.h>\n#include <gbdk/console.h>','#include <stdio.h>\n#include "platform.h"').replace('#include "initial.h"','#include "../full/initial.h"')
(p/'opening.c').write_text(s)
