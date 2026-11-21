COL_AMOUNT = 32
ROW_AMOUNT = 30

; River animation
RIVER_ANIM_SPEED = 4 ; frames between tile swaps
RIVER_ROWS = 4

.segment "ZEROPAGE"
river_timer: .res 1 ; counts frames until the next tile swap

.segment "BSS"
river_row_offset: .res RIVER_ROWS
river_row_active: .res 1

.segment "RODATA"
river_row_y: .byte 10, 11, 12, 13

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
    sta river_row_offset, Y

    clc
    adc #1

    iny
    cpy #RIVER_ROWS
    bcc @next_row

	rts
.endproc

.proc update_rivers
    inc river_timer

    lda river_timer
    cmp #RIVER_ANIM_SPEED
    bne @done

    lda #0
    sta river_timer

    ldx river_row_active
    inc river_row_offset, X

    cpx #RIVER_ROWS
    bcs @skip
    ldx #0

@skip:
    inc river_row_active
    lda river_row_active
    cmp #RIVER_ROWS
    bcc @done
    lda #0
    sta river_row_active

@done:
    rts
.endproc

.proc nmi_draw_active_river
    ldx river_row_active
    ldy river_row_y, X

    ; reset address latch
    lda PPU_STATUS

    ; high byte = $20 + (y >> 3)
    tya
    lsr
    lsr
    lsr
    ora #$20
    sta PPU_VRAM_ADDRESS2

    ; low byte = (y << 5) & $FF
    tya
    asl
    asl
    asl
    asl
    asl
    sta PPU_VRAM_ADDRESS2

    lda river_row_offset, X
    tay

    ldx #0

@next_col:
    tya
    lsr
    bcs @even
@uneven:
    lda #TILE_RIVER_0
    jmp @done
@even:
    lda #TILE_RIVER_1
@done:
    sta PPU_VRAM_IO

    iny
    inx
    cpx #COL_AMOUNT
    bcc @next_col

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
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_RIVER_0
    .byte TILE_RIVER_0
    .byte TILE_RIVER_0
    .byte TILE_RIVER_0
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