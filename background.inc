.segment "CODE"

TILE_ZERO = $00
TILE_ROAD_NEUTRAL = $01
TILE_ROAD_TOP = $02
TILE_ROAD_BOTTOM = $03
TILE_PAVEMENT_TOP = $04
TILE_PAVEMENT_BOTTOM = $05

.proc init_background
    lda PPU_STATUS
    lda #$20
    sta PPU_VRAM_ADDRESS2
    lda #$00
    sta PPU_VRAM_ADDRESS2

    ldy #0
rowloop:
	lda background_rows, y
	ldx #32
colloop:
	sta PPU_VRAM_IO
	dex
	bne colloop
	iny
	cpy #30
	bne rowloop
	rts
.endproc

background_rows:
    .byte TILE_PAVEMENT_TOP
    .byte TILE_PAVEMENT_BOTTOM
    .byte TILE_ROAD_NEUTRAL
    .byte TILE_ROAD_TOP
    .byte TILE_ROAD_BOTTOM
    .byte TILE_ROAD_TOP
    .byte TILE_ROAD_BOTTOM
    .byte TILE_ROAD_TOP
    .byte TILE_ROAD_BOTTOM
    .byte TILE_ROAD_TOP
    .byte TILE_ROAD_BOTTOM
    .byte TILE_ROAD_NEUTRAL
    .byte TILE_PAVEMENT_TOP
    .byte TILE_PAVEMENT_BOTTOM
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO