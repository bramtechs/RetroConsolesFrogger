COL_AMOUNT = 32
ROW_AMOUNT = 30

; River animation
RIVER_ANIM_SPEED = 4 ; frames between tile swaps
RIVER_ROWS = 4

.segment "ZEROPAGE"
river_timer: .res 1 ; counts frames until the next tile swapcla
river_tile:  .res 1 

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
TILE_GRASS_0 = $01; looks the same as road neutral, just needs different palette
TILE_GRASS_1 = $08

.proc init_background
    jsr copy_background_nametable
    jsr copy_background_attribute_table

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

.proc copy_background_nametable
 ; Reset PPU write toggle, then point VRAM address at nametable 0
    lda PPU_STATUS

    ; PPU_VRAM_ADDRESS2 is 16-bit so we set high and low bit
    lda #$20
    sta PPU_VRAM_ADDRESS2
    lda #$00
    sta PPU_VRAM_ADDRESS2

    ; Loop which copy pastes the nametable pillar from left to right
    ldy #0
@rowloop:
	lda background_rows, Y
	ldx #COL_AMOUNT
@colloop:
	sta PPU_VRAM_IO
	dex
	bne @colloop
	iny
	cpy #ROW_AMOUNT
	bne @rowloop

    rts
.endproc

.proc copy_background_attribute_table
    ; Reset PPU write toggle, then point VRAM address at attribute table 0
    lda PPU_STATUS
    lda #$23
    sta PPU_VRAM_ADDRESS2
    lda #$C0
    sta PPU_VRAM_ADDRESS2

    ; Loop which copy paste the attribute pillar from left to right.
    ldy #0
@rowloop:
	lda background_attribs, Y
	ldx #(COL_AMOUNT / 4)
@colloop:
	sta PPU_VRAM_IO
	dex
	bne @colloop
	iny
	cpy #(ROW_AMOUNT / 4)
	bne @rowloop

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

.proc river_draw_lanes
    ldx #0                      ; X = which row (0 .. RIVER_ROWS-1)
    ldy #0                      ; Y = next cell of lane_rows (0 .. 127)
    @row:
        lda river_row_offset, x ; A = this row's animation offset
        and #1                  ; keep only odd/even -> 0 or 1
        ora #TILE_RIVER_0       ; $06 + 0 or 1 -> tile of the FIRST column
        sta river_tile          ; remember it
        @cell:
            lda river_tile      ; A = tile for this column
            sta lane_rows, y    ; put it on the board
            eor #1              ; $06 <-> $07: next column uses the other tile
            sta river_tile      ; remember it
            iny                 ; next cell
            tya                 ; A = cell number
            and #31             ; becomes 0 when a new row of 32 cells starts
            bne @cell           ; not at the end of the row -> next column
        inx                     ; next row
        cpx #RIVER_ROWS         ; done all rows?
        bne @row                ; no -> repeat
    rts
.endproc

; .proc nmi_draw_active_river
;     ;; === draw the tile itself ===
;     ldx river_row_active
;     ldy river_row_y, X

;     ; reset address latch
;     lda PPU_STATUS

;     ; high byte = $20 + (y >> 3)
;     tya
;     lsr
;     lsr
;     lsr
;     ora #$20
;     sta PPU_VRAM_ADDRESS2

;     ; low byte = (y << 5) & $FF
;     tya
;     asl
;     asl
;     asl
;     asl
;     asl
;     sta PPU_VRAM_ADDRESS2

;     lda river_row_offset, X
;     tay

;     ldx #0

; @next_col:
;     tya
;     lsr
;     bcs @even
; @uneven:
;     lda #TILE_RIVER_0
;     jmp @done
; @even:
;     lda #TILE_RIVER_1
; @done:
;     sta PPU_VRAM_IO

;     iny
;     inx
;     cpx #COL_AMOUNT
;     bcc @next_col

;     rts
; .endproc

; My beautiful nametable pillar
.segment "RODATA"
background_rows:
    .byte TILE_ZERO; 0
    .byte TILE_ZERO
    .byte TILE_ZERO
    .byte TILE_ZERO

    .byte TILE_ZERO; 2
    .byte TILE_ZERO
    .byte TILE_ZERO;
    .byte TILE_ZERO

    .byte TILE_ZERO; 3
    .byte TILE_ZERO
    .byte TILE_RIVER_0;
    .byte TILE_RIVER_0

    .byte TILE_RIVER_0; 4
    .byte TILE_RIVER_0
    .byte TILE_PAVEMENT_TOP
    .byte TILE_PAVEMENT_BOTTOM

    .byte TILE_ROAD_NEUTRAL; 5
    .byte TILE_ROAD_TOP
    .byte TILE_ROAD_BOTTOM
    .byte TILE_ROAD_TOP

    .byte TILE_ROAD_BOTTOM; 6
    .byte TILE_ROAD_TOP
    .byte TILE_ROAD_BOTTOM
    .byte TILE_ROAD_TOP

    .byte TILE_ROAD_BOTTOM; 7
    .byte TILE_ROAD_NEUTRAL
    .byte TILE_PAVEMENT_TOP
    .byte TILE_PAVEMENT_BOTTOM

    .byte TILE_ZERO; 8
    .byte TILE_ZERO

; https://www.nesdev.org/wiki/PPU_attribute_tables
background_attribs:
    .byte %00000000; 0
    .byte %00000000; 1
    .byte %01010000; 2 (tile rows 10-11 = river, bottom half)
    .byte %00000101; 3 (tile rows 12-13 = river, top half)
    .byte %00000000; 4
    .byte %00000000; 5
    .byte %00000000; 6
    .byte %00000000; 7
