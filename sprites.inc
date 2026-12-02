; OAM
; Byte 0: Sprite Top Y (delayed by 1 scanline)
; Byte 1: Tile index
; Byte 2:
; 76543210 - Attributes
; ||||||||
; ||||||++- Palette (4 to 7) of sprite
; |||+++--- Unimplemented (read 0)
; ||+------ Priority (0: in front of background; 1: behind background)
; |+------- Flip sprite horizontally
; +-------- Flip sprite vertically
; Byte 3: Sprite Left X (use PPUMASK for left clipping)

AFLAG_PALETTE = %00000011
AFLAG_PRIORITY = %00100000
AFLAG_FLIP_X = %01000000
AFLAG_FLIP_Y = %10000000

BYTES_PER_SPRITE = 4
SPRITE_COUNT = 64

SPR_X = $03 ; Sprite X (left)
SPR_Y = $00 ; Sprite Y (top + 1)
SPR_INDEX = $01 ; Sprite index
SPR_ATTRIBUTES = $02 ; Sprite attribute

; used for sprite cycling. 
.segment "ZEROPAGE"
next_oam_sprite: 		.res 1; offset in bytes

.segment "OAM"
oam: 				.res SPRITE_COUNT * BYTES_PER_SPRITE

.segment "CODE"

.macro next_sprite
	.repeat 4
	inc next_oam_sprite
	.endrepeat
.endmacro

.proc reset_sprites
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

	next_sprite
	; HACK: start offset needs to stay even or frogs 
	; and cars will write past the end of the OAM
	next_sprite

.endproc

.proc transfer_oam
	; transfer sprite OAM data using DMA
	ldx #0
	stx PPU_SPRRAM_ADDRESS
	lda #>oam
	sta SPRITE_DMA

	rts
.endproc

.segment "RODATA"
default_palette:
; Backgrounds
pal_tile_0: .byte $0F,$2D,$28,$3D ; 0 (road tiles)
pal_tile_1: .byte $0F,$21,$11,$17 ; 1 (river & log)
pal_tile_2: .byte $0F,$09,$19,$16 ; 2 (grass)
pal_tile_3: .byte $0F,$00,$10,$30 ; 

; Sprites
pal_sprite_0: .byte $0F,$1A,$2A,$2B ; 0 (froggy player 1)
pal_sprite_1: .byte $0F,$17,$27,$34 ; 1 (froggy player 2)
pal_sprite_2: .byte $0F,$37,$16,$3D ; 2 (cars)
pal_sprite_3: .byte $0F,$12,$22,$32 ; 
