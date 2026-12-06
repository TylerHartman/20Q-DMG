;--------------------------------------------------------
; File Created by SDCC : free open source ISO C Compiler
; Version 4.5.1 #15267 (Linux)
;--------------------------------------------------------
	.module pcm
	
;--------------------------------------------------------
; Public variables in this module
;--------------------------------------------------------
	.globl _pcm_timer
	.globl _fx_left
	.globl _fx_addr
	.globl _pcm_addr
	.globl _ready
	.globl _fx_priority
	.globl _fx_bank
	.globl _pcm_gain
	.globl _fx_gain_addr
	.globl _pcm_gain_addr
	.globl _pcm_bank
	.globl _pcm_no_vram
	.globl _pcm_mode
;--------------------------------------------------------
; special function registers
;--------------------------------------------------------
;--------------------------------------------------------
; ram data
;--------------------------------------------------------
	.area _DATA
_pcm_mode::
	.ds 1
_pcm_no_vram::
	.ds 1
_pcm_bank::
	.ds 2
_pcm_gain_addr::
	.ds 2
_fx_gain_addr::
	.ds 2
_pcm_gain::
	.ds 1
_fx_bank::
	.ds 1
_fx_priority::
	.ds 1
_ready::
	.ds 1
_pcm_addr::
	.ds 2
_fx_addr::
	.ds 2
_fx_left::
	.ds 2
_mixed:
	.ds 16
_scale_page:
	.ds 1
_pcm_saved_sp:
	.ds 2
;--------------------------------------------------------
; ram data
;--------------------------------------------------------
	.area _INITIALIZED
;--------------------------------------------------------
; absolute external ram data
;--------------------------------------------------------
	.area _DABS (ABS)
;--------------------------------------------------------
; global & static initialisations
;--------------------------------------------------------
	.area _HOME
	.area _GSINIT
	.area _GSFINAL
	.area _GSINIT
;--------------------------------------------------------
; Home
;--------------------------------------------------------
	.area _HOME
	.area _HOME
;--------------------------------------------------------
; code
;--------------------------------------------------------
	.area _CODE
;pcm.c:26: static void mix_effect(void) __naked {
;	---------------------------------
; Function mix_effect
; ---------------------------------
_mix_effect:
;pcm.c:193: __endasm;
	ld	hl,#_fx_addr
	ld	a,(hl+)
	ld	h,(hl)
	ld	l,a
	ld	(_pcm_saved_sp),sp
	ld	sp,hl
	ld	hl,#_mixed
	pop	de
	ld	a,e
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,e
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	a,d
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,d
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	pop	de
	ld	a,e
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,e
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	a,d
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,d
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	pop	de
	ld	a,e
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,e
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	a,d
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,d
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	pop	de
	ld	a,e
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,e
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	a,d
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,d
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	pop	de
	ld	a,e
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,e
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	a,d
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,d
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	pop	de
	ld	a,e
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,e
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	a,d
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,d
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	pop	de
	ld	a,e
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,e
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	a,d
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,d
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	pop	de
	ld	a,e
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,e
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	a,d
	xor	a,(hl)
	and	a,#0xee
	rrca
	ld	b,a
	ld	a,d
	or	a,(hl)
	sub	a,b
	ld	(hl+),a
	ld	hl,#_pcm_saved_sp
	ld	a,(hl+)
	ld	h,(hl)
	ld	l,a
	ld	sp,hl
	ret
;pcm.c:194: }
;pcm.c:197: static void copy16(uint8_t *dst, const uint8_t *src) __naked __sdcccall(1) {
;	---------------------------------
; Function copy16
; ---------------------------------
_copy16:
;pcm.c:252: __endasm;
	ld	(_pcm_saved_sp),sp
	ld	h,b
	ld	l,c
	ld	sp,hl
	ld	h,d
	ld	l,e
	pop	de
	ld	a,e
	ld	(hl+),a
	ld	a,d
	ld	(hl+),a
	pop	de
	ld	a,e
	ld	(hl+),a
	ld	a,d
	ld	(hl+),a
	pop	de
	ld	a,e
	ld	(hl+),a
	ld	a,d
	ld	(hl+),a
	pop	de
	ld	a,e
	ld	(hl+),a
	ld	a,d
	ld	(hl+),a
	pop	de
	ld	a,e
	ld	(hl+),a
	ld	a,d
	ld	(hl+),a
	pop	de
	ld	a,e
	ld	(hl+),a
	ld	a,d
	ld	(hl+),a
	pop	de
	ld	a,e
	ld	(hl+),a
	ld	a,d
	ld	(hl+),a
	pop	de
	ld	a,e
	ld	(hl+),a
	ld	a,d
	ld	(hl+),a
	ld	hl,#_pcm_saved_sp
	ld	a,(hl+)
	ld	h,(hl)
	ld	l,a
	ld	sp,hl
	ret
;pcm.c:253: }
;pcm.c:256: static void rescale(void) __naked {
;	---------------------------------
; Function rescale
; ---------------------------------
_rescale:
;pcm.c:310: __endasm;
	ld	hl,#_mixed
	ld	a,(_scale_page)
	ld	d,a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ld	e,(hl)
	ld	a,(de)
	ld	(hl+),a
	ret
;pcm.c:311: }
;pcm.c:316: static void output_block(void) __naked {
;	---------------------------------
; Function output_block
; ---------------------------------
_output_block:
;pcm.c:360: __endasm;
	ld	hl,#_mixed
	xor	a,a
	ldh	(0x1a),a
	ld	a,(_pcm_gain)
	ldh	(0x24),a
	ld	a,(hl+)
	ldh	(0x30),a
	ld	a,(hl+)
	ldh	(0x31),a
	ld	a,(hl+)
	ldh	(0x32),a
	ld	a,(hl+)
	ldh	(0x33),a
	ld	a,(hl+)
	ldh	(0x34),a
	ld	a,(hl+)
	ldh	(0x35),a
	ld	a,(hl+)
	ldh	(0x36),a
	ld	a,(hl+)
	ldh	(0x37),a
	ld	a,(hl+)
	ldh	(0x38),a
	ld	a,(hl+)
	ldh	(0x39),a
	ld	a,(hl+)
	ldh	(0x3a),a
	ld	a,(hl+)
	ldh	(0x3b),a
	ld	a,(hl+)
	ldh	(0x3c),a
	ld	a,(hl+)
	ldh	(0x3d),a
	ld	a,(hl+)
	ldh	(0x3e),a
	ld	a,(hl+)
	ldh	(0x3f),a
	ld	a,#0x80
	ldh	(0x1a),a
	ld	a,#0x87
	ldh	(0x1e),a
	ret
;pcm.c:361: }
;pcm.c:365: void pcm_timer(void) __naked __interrupt {
;	---------------------------------
; Function pcm_timer
; ---------------------------------
_pcm_timer::
;pcm.c:615: __endasm;
	push	af
	push	bc
	push	de
	push	hl
	ld	a,(_ready)
	or	a,a
	jr	z,00801$
	call	_output_block
	jr	00802$
00801$:
	xor	a,a
	ldh	(0x1a),a
	ld	a,(_pcm_mode)
	or	a,a
	jr	nz,00802$
	ld	hl,#_fx_left
	ld	a,(hl+)
	or	a,(hl)
	jr	nz,00802$
	ldh	(0x07),a
00802$:
	ld	a,(_pcm_mode)
	or	a,a
	jp	z,00820$
	ld	(_ready),a
	ld	hl,#_pcm_bank
	ld	a,(hl+)
	ld	(0x2000),a
	ld	a,(hl)
	ld	(0x3000),a
	ld	hl,#_pcm_addr
	ld	a,(hl+)
	ld	c,a
	ld	b,(hl)
	ld	de,#_mixed
	call	_copy16
	ld	hl,#_pcm_gain_addr
	ld	a,(hl+)
	ld	c,a
	ld	b,(hl)
	ld	a,(bc)
	ld	c,a
	dec	hl
	inc	(hl)
	jr	nz,00803$
	inc	hl
	inc	(hl)
00803$:
	ld	hl,#_pcm_addr
	ld	a,(hl)
	add	a,#0x10
	ld	(hl+),a
	jr	nc,00805$
	inc	(hl)
	ld	a,(hl)
	cp	a,#0x7c
	jr	nz,00806$
	ld	(hl),#0x40
	ld	hl,#_pcm_gain_addr
	xor	a,a
	ld	(hl+),a
	ld	(hl),#0x7c
	ld	hl,#_pcm_bank
	inc	(hl)
	jr	nz,00806$
	inc	hl
	inc	(hl)
	jr	00806$
00805$:
;	End of the soundtrack is five blocks into bank 405.
;	The common path checks only the low byte of the cursor.
	cp	a,#0x50
	jr	nz,00806$
	ld	a,(hl)
	cp	a,#0x40
	jr	nz,00806$
	ld	hl,#_pcm_bank
	ld	a,(hl+)
	cp	a,#0x95
	jr	nz,00806$
	ld	a,(hl)
	cp	a,#0x01
	jr	nz,00806$
	ld	(hl),#0
	dec	hl
	ld	(hl),#80
	ld	hl,#_pcm_addr
	xor	a,a
	ld	(hl+),a
	ld	(hl),#0x40
	ld	hl,#_pcm_gain_addr
	ld	(hl+),a
	ld	(hl),#0x7c
00806$:
	ld	hl,#_fx_left
	ld	a,(hl+)
	or	a,(hl)
	jp	z,00840$
	call	00850$
;	C = music gain, B = effect gain. Only one needs normalization.
	ld	a,c
	cp	a,b
	jr	z,00809$
	jr	nc,00808$
	add	a,a
	add	a,a
	add	a,a
	add	a,#0x40
	add	a,b
	ld	(_scale_page),a
	ld	a,#79
	ld	(0x2000),a
	ld	c,b
	call	_rescale
	ld	a,(_fx_bank)
	ld	(0x2000),a
	jr	00809$
00808$:
;	Effect quieter: use a pre-scaled variant in banks 406..482.
	ld	a,#1
	ld	(0x3000),a
	ld	a,c
	dec	a
	ld	b,a
	add	a,a
	add	a,b
	add	a,a
	add	a,a
	sub	a,b
	add	a,#86
	ld	b,a
	ld	a,(_fx_bank)
	add	a,b
	ld	(0x2000),a
00809$:
	ld	a,c
	swap	a
	or	a,c
	ld	(_pcm_gain),a
	call	_mix_effect
	jr	00830$
00820$:
	ld	hl,#_fx_left
	ld	a,(hl+)
	or	a,(hl)
	jr	nz,00821$
	ld	(_ready),a
	jr	00841$
00821$:
	ld	a,#1
	ld	(_ready),a
	call	00850$
	ld	a,b
	swap	a
	or	a,b
	ld	(_pcm_gain),a
	ld	hl,#_fx_addr
	ld	a,(hl+)
	ld	c,a
	ld	b,(hl)
	ld	de,#_mixed
	call	_copy16
00830$:
	ld	hl,#_fx_addr
	ld	a,(hl)
	add	a,#0x10
	ld	(hl+),a
	jr	nc,00831$
	inc	(hl)
	ld	a,(hl)
	cp	a,#0x7c
	jr	nz,00831$
	ld	(hl),#0x40
	ld	hl,#_fx_gain_addr
	xor	a,a
	ld	(hl+),a
	ld	(hl),#0x7c
	ld	hl,#_fx_bank
	inc	(hl)
00831$:
	ld	hl,#_fx_left
	ld	a,(hl)
	sub	a,#1
	ld	(hl+),a
	jr	nc,00832$
	dec	(hl)
00832$:
	or	a,(hl)
	jr	nz,00841$
	ld	(_fx_priority),a
	jr	00841$
00840$:
	ld	a,c
	swap	a
	or	a,c
	ld	(_pcm_gain),a
00841$:
	xor	a,a
	ld	(0x3000),a
	ldh	a,(__current_bank)
	ld	(0x2000),a
;	Keep the exact V5.3.1/V5.6 VRAM safety policy.
	ld	a,(_pcm_no_vram)
	or	a,a
	jr	nz,00844$
	ldh	a,(0x40)
	rlca
	jr	nc,00844$
00842$:
	ldh	a,(0x41)
	bit	1,a
	jr	nz,00843$
	ldh	a,(0x44)
	cp	a,#0x90
	jr	c,00842$
	cp	a,#0x99
	jr	nc,00842$
	jr	00844$
00843$:
	ldh	a,(0x41)
	bit	1,a
	jr	nz,00843$
00844$:
	pop	hl
	pop	de
	pop	bc
	pop	af
	reti
00850$:
;	Select original effect bank and read/advance its gain cursor.
;	Preserves C, returns effect gain in B.
	xor	a,a
	ld	(0x3000),a
	ld	a,(_fx_bank)
	ld	(0x2000),a
	ld	hl,#_fx_gain_addr
	ld	a,(hl+)
	ld	e,a
	ld	d,(hl)
	ld	a,(de)
	ld	b,a
	dec	hl
	inc	(hl)
	jr	nz,00851$
	inc	hl
	inc	(hl)
00851$:
	ret
;pcm.c:616: }
	.area _CODE
	.area _INITIALIZER
	.area _CABS (ABS)
	.org 0x0050
___ISR_VECTOR_TIMER:
	.db #0xc3	; 195
	.dw _pcm_timer
