COL_AMOUNT = 32
ROW_AMOUNT = 30

; River animation
RIVER_ANIM_SPEED = 16 ; frames between tile swaps
RIVER_ROWS = 4

.segment "ZEROPAGE"
river_timer: .res 1 ; counts frames until the next tile swap
river_tile: .res 1 ; tile the NMI writes to the river rows
river_dirty: .res 1 ; 1 = NMI must upload the river rows this vblank

.segment "BSS"
river_row_frame: .res RIVER_ROWS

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

	; rivers rows start with offset time
    ldy #0
    lda #0
@next_row:
    sta river_row_frame, Y

    clc
    adc #1

    iny
    cpy #RIVER_ROWS
    bcc @next_row

	rts
.endproc

.proc update_river
    inc river_timer
    lda river_timer
    cmp #RIVER_ANIM_SPEED
    bne done

    lda #0
    sta river_timer

    ; toggle between TILE_RIVER_0 and TILE_RIVER_1
    lda river_tile
    eor #(TILE_RIVER_0 ^ TILE_RIVER_1)
    sta river_tile

    lda #1
    sta river_dirty
done:
    rts
.endproc

.proc nmi_draw_rivers
    rts
.endproc

;.proc nmi_draw_river
;    lda river_dirty
;    beq done
;
;    ; reset address latch, then point VRAM at the first river row
;    ; (row y starts at $2000 + y * 32)
;    lda PPU_STATUS
;    lda #>($2000 + RIVER_FIRST_ROW * COL_AMOUNT)
;    sta PPU_VRAM_ADDRESS2
;    lda #<($2000 + RIVER_FIRST_ROW * COL_AMOUNT)
;    sta PPU_VRAM_ADDRESS2
;
;    ; river rows are consecutive, so write them all in one run
;    lda river_tile
;    ldx #(RIVER_ROW_COUNT * COL_AMOUNT)
;loop:
;    sta PPU_VRAM_IO
;    dex
;    bne loop
;
;    lda #0
;    sta river_dirty
;done:
;    rts
;.endproc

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