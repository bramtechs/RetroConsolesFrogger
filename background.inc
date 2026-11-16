.segment "CODE"

; Tile ID's
TILE_ZERO = $00
TILE_ROAD_NEUTRAL = $01
TILE_ROAD_TOP = $02
TILE_ROAD_BOTTOM = $03
TILE_PAVEMENT_TOP = $04
TILE_PAVEMENT_BOTTOM = $05
TILE_RIVER_0 = $06
TILE_RIVER_1 = $07

; Constants for loop
COL_AMOUNT = 32
ROW_AMOUNT = 30

.proc init_background
    ; Reset PPU write toggle, then point VRAM address at nametable 0
    lda PPU_STATUS
    lda #$20
    sta PPU_VRAM_ADDRESS2
    lda #$00
    sta PPU_VRAM_ADDRESS2

    ; Loop which copy pastes the nametable pillar from left to right
    ldy #0
rowloop:
	lda background_rows, y
	ldx #COL_AMOUNT
colloop:
	sta PPU_VRAM_IO
	dex
	bne colloop
	iny
	cpy #ROW_AMOUNT
	bne rowloop
	rts
.endproc

; My beautiful nametable pillar
background_rows:
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_RIVER_0
    .byte TILE_RIVER_0
    .byte TILE_RIVER_0
    .byte TILE_RIVER_0
    .byte TILE_ZERO
    .byte TILE_ZERO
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