COL_AMOUNT = 32
ROW_AMOUNT = 30
ATTR_ROW_AMOUNT = (ROW_AMOUNT + 3) / 4 ; 8, round up: last attribute row is half-used

; River animation
RIVER_ANIM_SPEED = 4 ; frames between tile swaps
RIVER_ROWS = 8

; Grass config
GRASS_DETAIL_CHANCE = 60; X/255 chance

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
TILE_ZERO               = 0
TILE_ROAD_NEUTRAL       = 1
TILE_ROAD_TOP           = 2
TILE_ROAD_BOTTOM        = 3
TILE_PAVEMENT_TOP       = 4
TILE_PAVEMENT_BOTTOM    = 5
TILE_RIVER_0            = 6
TILE_RIVER_1            = 7
TILE_NEST_FILLED_TL     = 12
TILE_NEST_FILLED_TR     = 13
TILE_NEST_FILLED_BL     = 14
TILE_NEST_FILLED_BR     = 15

TILE_GRASS_ANY  = $FF; algorithm will pick a grass tile
TILE_GRASS_0    = 1; looks the same as road neutral, just needs different palette
TILE_GRASS_1    = 10; detail 1
TILE_GRASS_2    = 11; detail 2 (flower)

TILE_TRACK_0 = $09

TILE_UI_FLY = $1E
TILE_UI_FROG = $1F

TILE_DIGIT_ZERO = $30

.proc init_background
    jsr copy_background_nametable
    jsr copy_background_attribute_table
    jsr draw_hedge              ; closed nest tiles over tile rows 2-3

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
	ldx #COL_AMOUNT
@colloop:
	lda background_rows, Y
    cmp #TILE_GRASS_ANY
    bne @write                  ; skip grass code if not grass

    ; pick grass detail "randomly"
    jsr next_random_byte        ; A becomes random byte
    cmp #GRASS_DETAIL_CHANCE
    bcs @plain_grass            ; A >= chance, no detail

    lsr                         ; carry = bit 0 of the random byte
    lda #TILE_GRASS_1
    bcc @write
    lda #TILE_GRASS_2
    jmp @write
@plain_grass:
    lda #TILE_GRASS_0
@write:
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
	cpy #ATTR_ROW_AMOUNT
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

; TODO: jens rewrite function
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
            sta water_lane_rows, y    ; put it on the board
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


; --- TODO make this stuff level dependent ---
; My beautiful nametable pillar
.segment "RODATA"
background_rows:
    .byte TILE_ZERO ; 0
    .byte TILE_ZERO
    .byte TILE_GRASS_ANY
    .byte TILE_GRASS_ANY

    .byte TILE_RIVER_0; 1
    .byte TILE_RIVER_0
    .byte TILE_RIVER_0;
    .byte TILE_RIVER_0

    .byte TILE_RIVER_0; 2
    .byte TILE_RIVER_0
    .byte TILE_RIVER_0;
    .byte TILE_RIVER_0

    .byte TILE_GRASS_ANY; 3
    .byte TILE_GRASS_ANY
    .byte TILE_PAVEMENT_TOP
    .byte TILE_PAVEMENT_BOTTOM

    .byte TILE_ROAD_NEUTRAL; 4
    .byte TILE_ROAD_TOP
    .byte TILE_ROAD_BOTTOM
    .byte TILE_ROAD_TOP

    .byte TILE_ROAD_BOTTOM; 5
    .byte TILE_ROAD_TOP
    .byte TILE_ROAD_BOTTOM
    .byte TILE_ROAD_TOP

    .byte TILE_ROAD_BOTTOM; 6
    .byte TILE_ROAD_NEUTRAL
    .byte TILE_PAVEMENT_TOP
    .byte TILE_PAVEMENT_BOTTOM

    .byte TILE_GRASS_ANY; 7
    .byte TILE_GRASS_ANY

; https://www.nesdev.org/wiki/PPU_attribute_tables
; 7654 3210
; |||| ||++- Color bits 3-2 for top left quadrant of this byte
; |||| ++--- Color bits 3-2 for top right quadrant of this byte
; ||++------ Color bits 3-2 for bottom left quadrant of this byte
; ++-------- Color bits 3-2 for bottom right quadrant of this byte
background_attribs:
    ; the same attributes are used for the whole row in our case
    
    .byte %11111010; 0 (tile rows 2-3 = nests, bottom half uses palette 3, rows 0-1 stay palette 2)s
    .byte %01010101; 1
    .byte %01010101; 2 (tile rows 10-11 = river, bottom half)
    .byte %00001010; 3 (tile rows 12-13 = river, top half)
    .byte %00000000; 4
    .byte %00000000; 5
    .byte %00000000; 6
    .byte %10101010; 7
