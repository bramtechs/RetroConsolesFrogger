COL_AMOUNT = 32
ROW_AMOUNT = 30
MAX_RIVERS = 3

.segment "BSS"

river_rows: .res MAX_RIVERS; every row that needs river animation
river_state: .res (ROW_AMOUNT * MAX_RIVERS)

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

.proc init_background
    ; Reset PPU write toggle, then point VRAM address at nametable 0
    lda PPU_STATUS

    ; PPU_VRAM_ADDRESS2 is 16-bit so we set high and low bit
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

.proc draw_background
    lda #8
    tay

    jsr draw_animated_river
    iny

    jsr draw_animated_river
    iny

    jsr draw_animated_river
    iny

    jsr draw_animated_river
    iny

    rts
.endproc

; y for row
.proc draw_animated_river
    ; Reset vram write address
    lda PPU_STATUS

    ; PPU_VRAM_ADDRESS2 is set to the row of the river
    ; we will draw
    tya
    clc
    adc #$20
    sta PPU_VRAM_ADDRESS2

    lda #$00
    sta PPU_VRAM_ADDRESS2

    ldx #0    
@next_col:
    lda #4
    sta PPU_VRAM_IO

    inx
    cpx #COL_AMOUNT
    bne @next_col

    rts
.endproc

; My beautiful nametable pillar
.segment "RODATA"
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