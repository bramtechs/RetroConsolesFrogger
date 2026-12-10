;*****************************************************************
; Sprite OAM Data area - copied to VRAM in NMI routine
;*****************************************************************

.segment "OAM"
oam: .res 0	; sprite OAM data
; check included files

.include "rng.inc"
.include "collisions.inc"
.include "sprites.inc"
.include "sound.inc"
.include "input.inc"
.include "nests.inc"
.include "levels.inc"
.include "froggy.inc"; keep before cars.inc!
.include "cars.inc"
.include "water_lanes.inc"
.include "logs.inc"
.include "splats.inc"; keep after other sprite drawing files
.include "background.inc"
.include "ui.inc"
.include "ui_pause.inc"

;*****************************************************************
; Define NES control register values
;*****************************************************************

; Define PPU Registers
PPU_CONTROL = $2000 ; PPU Control Register 1 (Write)
PPU_MASK = $2001 ; PPU Control Register 2 (Write)
PPU_STATUS = $2002; PPU Status Register (Read)
PPU_SPRRAM_ADDRESS = $2003 ; PPU SPR-RAM Address Register (Write)
PPU_SPRRAM_IO = $2004 ; PPU SPR-RAM I/O Register (Write)
PPU_VRAM_ADDRESS1 = $2005 ; PPU VRAM Address Register 1 (Write)
PPU_VRAM_ADDRESS2 = $2006 ; PPU VRAM Address Register 2 (Write)
PPU_VRAM_IO = $2007 ; VRAM I/O Register (Read/Write)
SPRITE_DMA = $4014 ; Sprite DMA Register

; Define APU Registers
APU_DM_CONTROL = $4010 ; APU Delta Modulation Control Register (Write)
APU_CLOCK = $4015 ; APU Sound/Vertical Clock Signal Register (Read/Write)
APU_FRAME_COUNTER = $4017

;*****************************************************************
; Define NES cartridge Header
;*****************************************************************

.segment "HEADER"
INES_MAPPER = 0 ; 0 = NROM
INES_MIRROR = 0 ; 0 = horizontal mirroring, 1 = vertical mirroring
INES_SRAM   = 0 ; 1 = battery backed SRAM at $6000-7FFF

.byte 'N', 'E', 'S', $1A ; ID 
.byte $02 ; 16k PRG bank count
.byte $01 ; 8k CHR bank count
.byte INES_MIRROR | (INES_SRAM << 1) | ((INES_MAPPER & $f) << 4)
.byte (INES_MAPPER & %11110000)
.byte $0, $0, $0, $0, $0, $0, $0, $0 ; padding

;*****************************************************************
; Import both the background and sprite character sets
;*****************************************************************

.segment "TILES"
.incbin "frogger.chr"

;*****************************************************************
; Define NES interrupt vectors
;*****************************************************************

.segment "VECTORS"
.word nmi
.word reset
.word irq

;*****************************************************************
; 6502 Zero Page Memory (256 bytes)
;*****************************************************************

.segment "ZEROPAGE"

nmi_ready:			.res 1 ; set to 1 to push a PPU frame update, 
					  	   ;        2 to turn rendering off next NMI
paused:             .res 1 ; 0 = running, 1 = paused
;*****************************************************************
; Remainder of normal RAM area
;*****************************************************************

.segment "BSS"
palette: .res 32 ; current palette buffer

;*****************************************************************
; Some useful functions
;*****************************************************************

.segment "CODE"
; ppu_update: waits until next NMI, turns rendering on (if not already), uploads OAM, palette, and nametable update to PPU
.proc ppu_update
	lda #1
	sta nmi_ready
	loop:
		lda nmi_ready
		bne loop
	rts
.endproc

; ppu_off: waits until next NMI, turns rendering off (now safe to write PPU directly via PPU_VRAM_IO)
.proc ppu_off
	lda #2
	sta nmi_ready
	loop:
		lda nmi_ready
		bne loop
	rts
.endproc

;*****************************************************************
; Main application entry point for starup/reset
;*****************************************************************

.segment "CODE"
.proc reset
	sei			; mask interrupts
	lda #0
	sta PPU_CONTROL	; disable NMI
	sta PPU_MASK	; disable rendering
	sta APU_DM_CONTROL	; disable DMC IRQ
	lda #$40
	sta APU_FRAME_COUNTER		; disable APU frame IRQ

	cld			; disable decimal mode
	ldx #$FF
	txs			; initialise stack

	; wait for first vBlank
	bit PPU_STATUS
wait_vblank:
	bit PPU_STATUS
	bpl wait_vblank

	; clear all RAM to 0
	lda #0
	ldx #0
clear_ram:
	sta $0000,x
	sta $0100,x
	sta $0200,x
	sta $0300,x
	sta $0400,x
	sta $0500,x
	sta $0600,x
	sta $0700,x
	inx
	bne clear_ram

	; place all sprites offscreen at Y=255
	lda #255
	ldx #0
clear_oam:
	sta oam,x
	inx
	inx
	inx
	inx
	bne clear_oam

; wait for second vBlank
wait_vblank2:
	bit PPU_STATUS
	bpl wait_vblank2
	
	; start the FamiStudio sound engine
	jsr sound_init

	; NES is initialized and ready to begin
	; - enable the NMI for graphical updates and jump to our main program
	lda #%10001000
	sta PPU_CONTROL
	jmp main
.endproc

;*****************************************************************
; NMI Routine - called every vBlank
;*****************************************************************

.segment "CODE"
.proc nmi
	; save registers
	pha
	txa
	pha
	tya
	pha

	lda nmi_ready
	bne :+ ; nmi_ready == 0 not ready to update PPU
		jmp ppu_update_end
	:
	lda game_status
	cmp next_status
	beq @check_ready
		; game_status is assumed to be transitioning
		lda #0
		sta PPU_MASK
		jsr initialize_state

		jmp ppu_update_end
	@check_ready:
		lda nmi_ready
		cmp #2 ; nmi_ready == 2 turns rendering off
		bne cont_render
		lda #0
		sta PPU_MASK
		sta nmi_ready
		jmp ppu_update_end
cont_render:
	; transfer sprite OAM data using DMA
	ldx #0
	stx PPU_SPRRAM_ADDRESS
	lda #>oam
	sta SPRITE_DMA

	; transfer current palette to PPU
	lda #%10101000 ; set horizontal nametable increment
	sta PPU_CONTROL 
	lda PPU_STATUS
	lda #$3F ; set PPU address to $3F00
	sta PPU_VRAM_ADDRESS2
	stx PPU_VRAM_ADDRESS2
	ldx #0 ; transfer the 32 bytes to VRAM
loop:
	lda palette, x
	sta PPU_VRAM_IO
	inx
	cpx #32
	bcc loop

	jsr draw_state

	; reset PPU scroll and nametable at end of NMI
	lda #%10101000
	sta PPU_CONTROL
	lda #0
	sta PPU_VRAM_ADDRESS1
	sta PPU_VRAM_ADDRESS1

	; enable rendering
	lda #%00011110
	sta PPU_MASK
	; flag PPU update complete
	ldx #0
	stx nmi_ready
ppu_update_end:

	; restore registers and return
	pla
	tay
	pla
	tax
	pla
	rti
.endproc

;*****************************************************************
; IRQ Clock Interrupt Routine
;*****************************************************************

.segment "CODE"
irq:
	rti

;*****************************************************************
; Main application logic section includes the game loop
;*****************************************************************
.segment "CODE"

.proc initialize_state
	@palette_loop:
		lda default_palette, x
		sta palette, x
		inx
		cpx #32
		bcc @palette_loop

	lda game_status
	cmp #GAME_STATE_TRANSITIONING
	bne :+
		lda next_status
		sta game_status
	:
	cmp #GAME_STATE_MENU
	beq @state_menu
	cmp #GAME_STATE_GAME_OVER
	beq @state_game_over

	@state_active:
		; start the background music
		lda #MUSIC_MAIN
		jsr play_music

		jsr init_background
		jsr init_scores
		; place our car sprites on the screen
		jsr init_frogs ; initialize the frog position and direction
		jsr init_cars
		jsr init_logs
		jsr init_splats
		jsr reset_nests
		
		rts
	@state_menu: ; Mark menu for redraw
		jsr clear_nametable

		lda dirty_flags
		ora #UI_DIRTY
		sta dirty_flags

		rts
	@state_game_over:
		jsr famistudio_music_stop
		jsr clear_nametable
		jsr init_game_over
		
		rts
.endproc

.proc draw_state
	lda game_status

	cmp #GAME_STATE_MENU
	beq @state_menu
	cmp #GAME_STATE_GAME_OVER
	beq @state_game_over
	
	@state_active:
		jsr water_lane_nmi_upload
		jsr nest_nmi_upload
		jsr draw_hud
		jsr draw_pause_hud

		lda #0
		sta dirty_flags ; clear dirty flags
		rts
	@state_menu:
		lda #UI_DIRTY
		bit dirty_flags
		bpl :+
			; Menu should be redrawn
			jsr draw_menu
		:

		lda #0
		sta dirty_flags ; clear dirty flags
		rts
	@state_game_over:
		jsr draw_game_over
		rts
.endproc

.proc check_game_over
    ldx #0
    @frog_loop:
        lda lives, x
        bne @frog_loop_end ; at least one froggy is still alive, so continue
        inx
        cpx players_amount
        bne @frog_loop
    @both_frogs_died:
        lda #GAME_STATE_TRANSITIONING
        sta game_status
        lda #GAME_STATE_GAME_OVER
        sta next_status
    @frog_loop_end:
    rts
.endproc

.proc check_pause_key
	; when in play scene check for pause input
	lda game_status
	cmp #GAME_STATE_ACTIVE
	bne @end

	lda buttons_pressed
	ora buttons_pressed+1
	and #PAD_START

	beq @end
	lda paused
	eor #1
	sta paused

	; music state
	cmp #1
	beq @pause_music
@resume_music:
	jsr famistudio_music_play
	jmp @end
@pause_music:
	jsr famistudio_music_pause

	@end:
	rts
.endproc

.proc gameplay_loop
	jsr poll_inputs ; read the gamepad buttons

	jsr sound_update

	lda game_status
	
	cmp #GAME_STATE_MENU
	beq @state_menu
	cmp #GAME_STATE_GAME_OVER
	beq @state_game_over

	@state_active:
		jsr check_game_over
		jsr check_pause_key

		lda paused
		cmp #1
		beq @skip_update

		jsr update_frogs; update position and direction of all frogs
		jsr update_cars ; move cars around
		jsr update_rivers ; advance river animation (drawn in NMI)
		jsr update_logs ; move the logs
		jsr update_water_lane ; calculate the tiles that need to be stored at the river

	@skip_update:
		jsr draw_frogs ; update OAM sprites of froggy
		jsr draw_cars
		jsr draw_splats

		; Enable rendering
		lda #1
 		sta nmi_ready
		rts
	@state_menu:
		; Rendering depends on transition state
		jsr update_selection
		rts
	@state_game_over:
		jsr update_game_over
		rts
.endproc

.proc main
	; TODO
	lda #2
	sta players_amount 
	
	lda #GAME_STATE_MENU
	sta game_status
 	; main application - rendering is currently off

 	; initialize palette table
 	ldx #0

 	; clear 1st name table
 	;jsr clear_nametable ; no longer need to do this since it's done per state
	jsr initialize_state
	
 	; get the screen to render
 	jsr ppu_update

 mainloop:
 	; skip updating if a change has not been drawn
 	lda nmi_ready
 	cmp #0
 	bne mainloop

	jsr gameplay_loop

 	jmp mainloop
.endproc

.segment "CODE"
.proc clear_nametable
 	lda PPU_STATUS ; reset address latch
 	lda #$20 ; set PPU address to $2000
 	sta PPU_VRAM_ADDRESS2
 	lda #$00
 	sta PPU_VRAM_ADDRESS2

 	; empty nametable
 	lda #0
 	ldy #30 ; clear 30 rows
 	rowloop:
 		ldx #32 ; 32 columns
 		columnloop:
 			sta PPU_VRAM_IO
 			dex
 			bne columnloop
 		dey
 		bne rowloop

 	; empty attribute table
 	ldx #64 ; attribute table is 64 bytes
 	loop:
 		sta PPU_VRAM_IO
 		dex
 		bne loop
 	rts
 .endproc
