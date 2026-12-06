#pragma bank 63
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "splash_data.h"
extern uint8_t gbc_mode;
/* Startup only; no audio interrupts or console font active yet. */
void startup_splash(void) BANKED {
    uint8_t lcdc = LCDC_REG, bgp = BGP_REG;
    DISPLAY_OFF;
    if (gbc_mode) {
        VBK_REG = VBK_TILES;
        /* DMG-inspired 15-bit palette, used only on the splash. */
        BCPS_REG = 0x80;
        BCPD_REG = 0xf3; BCPD_REG = 0x06;
        BCPD_REG = 0xb1; BCPD_REG = 0x06;
        BCPD_REG = 0x86; BCPD_REG = 0x19;
        BCPD_REG = 0xe1; BCPD_REG = 0x04;
    }
    /* Unsigned tile addresses 0x8000; BG map 0x9800. */
    LCDC_REG = 0x11;
    BGP_REG = 0xe4;
    SCX_REG = 0; SCY_REG = 0;
    set_bkg_data(0, SPLASH_TILES, splash_tiles);
    set_bkg_tiles(0, 0, 20, 18, splash_map);
    DISPLAY_ON;
    while (joypad() & J_START) vsync();
    while (!(joypad() & J_START)) vsync();
    while (joypad() & J_START) vsync();
    DISPLAY_OFF;
    if (gbc_mode) {
        /* Restore the game's normal grayscale palette. */
        BCPS_REG = 0x80;
        BCPD_REG = 0xff; BCPD_REG = 0x7f;
        BCPD_REG = 0xb5; BCPD_REG = 0x56;
        BCPD_REG = 0x4a; BCPD_REG = 0x29;
        BCPD_REG = 0; BCPD_REG = 0;
    }
    BGP_REG = bgp;
    LCDC_REG = lcdc & 0x7f;
    fill_bkg_rect(0, 0, 20, 18, 0);
    LCDC_REG = lcdc;
}
