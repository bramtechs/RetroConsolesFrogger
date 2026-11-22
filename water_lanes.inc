; this file manages the water lanes of the level.
; both background and logs write here to update the background tiles

LANE_COUNT     = 2 ; the amount of lanes in which logs moves 
                   ; a lane is the full width of the screen and 2 sprites or 16px tall

; LANE_ROW defines at which y level each lane sits, in tilemap units so not pixels
LANE0_ROW      = 10 ; y = 80
LANE1_ROW      = 12 ; y = 96


.segment "BSS"
; per lane: 32 tiles of the top row, then 32 tiles of the bottom row
lane_rows:   .res LANE_COUNT * 2 * 32 ; stores which tile to use

.segment "CODE"
; Main loop, every frame, after update_rivers and update_logs.
.proc water_lane_update
    jsr river_draw_lanes ; fill the lanes with animated water
    jsr draw_logs ; draw the logs on top of the water
    rts
.endproc


.macro upload_row       row_index, ppu_addr
    bit PPU_STATUS ; reset the PPU address latch
    lda #>(ppu_addr) ; high byte of the nametable address
    sta PPU_VRAM_ADDRESS2
    lda #<(ppu_addr)                ; low byte of the nametable address
    sta PPU_VRAM_ADDRESS2
    .repeat 32, i                   ; 32 times, one line of code per tile
        lda lane_rows + (row_index) * 32 + i    ; read tile i of the row
        sta PPU_VRAM_IO                         ; write it to the nametable
    .endrepeat
.endmacro

; NMI only. Call it after the OAM DMA, on frames your ready flag allows,
; then reset the scroll like you already do.
.proc water_lane_nmi_upload
    upload_row 0, ($2000 + (LANE0_ROW)     * 32) ; lane 0 top
    upload_row 1, ($2000 + (LANE0_ROW + 1) * 32) ; lane 0 bottom
    upload_row 2, ($2000 + (LANE1_ROW)     * 32) ; lane 1 top
    upload_row 3, ($2000 + (LANE1_ROW + 1) * 32) ; lane 1 bottom
    rts
.endproc