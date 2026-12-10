; this file manages the water lanes of the level.
; both background and logs write here to update the background tiles

LANE_COUNT     = 4 ; the amount of lanes in which logs moves 
                   ; a lane is the full width of the screen and 2 sprites or 16px tall
                   ; there can be at most 4 water lanes

; LANE_ROWS store at which y positon in tilemap units each row sits
LANE0_ROW = 4  ; y = 64
LANE1_ROW = 6  ; y = 80
LANE2_ROW = 8 ; y = 96
LANE3_ROW = 10 ; y = 96

LANE_HEIGHT_PIXELS = 16

TILES_PER_ROW = 32

.segment "BSS"
; per lane: 32 tiles of the top row, then 32 tiles of the bottom row
; for now only 4 lanes allowed or 8 tile rows, more then that overflows an 8 bit number
; so we cant represent the offset in the water_lane_rows
water_lane_rows:  .res LANE_COUNT * 2 * 32 ; stores which tile to use
river_row_offset: .res LANE_COUNT * 2
river_row_active: .res 1

.segment "ZEROPAGE"
river_timer: .res 1 ; counts frames until the next tile swapcla
river_tile:  .res 1

.segment "CODE"

; Main loop, every frame, after update_rivers and update_logs.
.proc water_lane_update
    jsr river_draw_lanes ; fill the lanes with animated water
    jsr draw_logs ; draw the logs on top of the water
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

    cpx #(LANE_COUNT * 2)
    bcs @skip
    ldx #0

@skip:
    inc river_row_active
    lda river_row_active
    cmp #(LANE_COUNT * 2)
    bcc @done
    lda #0
    sta river_row_active

@done:
    rts
.endproc

; TODO: jens rewrite function
.proc river_draw_lanes
    ldx #0 ; row: 0 untill RIVER_ROWS - 1
    ldy #0 ; cell of lane_rows 0 untill 127
    @row:
        lda river_row_offset, x ; this row's animation offset
        and #1 ; keep only odd or even
        beq @tile1
            lda #TILE_RIVER_0 
            jmp @end_tile_select
        @tile1:
            lda #TILE_RIVER_1

        @end_tile_select:
        sta river_tile 
        @cell:
            lda river_tile ; A = tile for this column
            sta water_lane_rows, y ; put it on the board
            eor #1 ; flip the last bit to toggle between the two tiles each cell
            sta river_tile
            iny ; next cell
            tya
            and #31 ; becomes 0 when a new row of 32 cells starts
            bne @cell
        inx ; next row
        cpx #(LANE_COUNT * 2)
        bne @row
    rts
.endproc

.macro upload_row       row_index, ppu_address
    bit PPU_STATUS ; reset the PPU address latch
    lda #>(ppu_address) ; high byte of the nametable address
    sta PPU_VRAM_ADDRESS2
    lda #<(ppu_address) ; low byte of the nametable address
    sta PPU_VRAM_ADDRESS2

    ; assembler repeat version upload, faster
    ; 32 magic number is TILES_PER_ROW, doesnt compile if i use that tho
    .repeat 32, i ; for each tile in the row upload it 
        lda water_lane_rows + (row_index * TILES_PER_ROW) + i ; read tile i of the row
        sta PPU_VRAM_IO ; write it to the nametable (auto increments)
    .endrepeat

    ; loop version upload, slower (uses , x addressing)
    ; ldx #0
    ; :
    ;     lda water_lane_rows + (row_index) * TILES_PER_ROW, x ; get the correct tile
    ;     sta PPU_VRAM_IO ; write to nametable (auto increments)

    ;     inx
    ;     cpx #TILES_PER_ROW
    ;     bne :-
.endmacro

; possible optimalization if this would become too slow when adding river:
; upload only certain rows each frame
.proc water_lane_nmi_upload
    ; each lane is made up of two tile rows
    
    ; upload each row (2 per lane)
 
    ; first lane
    upload_row 0, ($2000 + (LANE0_ROW)     * TILES_PER_ROW) ; lane 0 top
    upload_row 1, ($2000 + (LANE0_ROW + 1) * TILES_PER_ROW) ; lane 0 bottom

    ;second lane
    upload_row 2, ($2000 + (LANE1_ROW)     * TILES_PER_ROW) ; lane 1 top
    upload_row 3, ($2000 + (LANE1_ROW + 1) * TILES_PER_ROW) ; lane 1 bottom

    ;second lane
    upload_row 4, ($2000 + (LANE2_ROW)     * TILES_PER_ROW) ; lane 2 top
    upload_row 5, ($2000 + (LANE2_ROW + 1) * TILES_PER_ROW) ; lane 2 bottom

    upload_row 6, ($2000 + (LANE3_ROW)     * TILES_PER_ROW) ; lane 3 top
    upload_row 7, ($2000 + (LANE3_ROW + 1) * TILES_PER_ROW) ; lane 3 bottom

    rts
.endproc
