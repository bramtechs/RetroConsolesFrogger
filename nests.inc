; Nests at the top of the screen
; Each nest is 2x2 tiles (one frog big) and is drawn on the background
; Landing in an empty nest fills it (its tiles are swapped to the closed nest) and respawns the frog
; The nests sit on the top row froggy can reach (y = FROGGY_MIN_Y_POS, tile rows 2-3)
; AABB to detect if frog has reached nest

NEST_COUNT        = 5
NEST_Y_POS        = FROGGY_MIN_Y_POS           ; same coordinates as a frog standing in the nest
NEST_TILE_ROW     = (NEST_Y_POS + 1) / 8       ; first tile row of the nests (2)
NEST_TILE_WIDTH   = 2
NEST_TILE_HEIGHT  = 2
NEST_RESET_DELAY  = 90 ; frames between the last nest being filled and the nests being emptied again

NEST_LOWEWST_Y_POS = 24 ; starting y level from the bottom in pixels

.segment "ZEROPAGE"
nest_filled:       .res NEST_COUNT ; 0 = empty, otherwise (player index + 1) of the frog that filled it
nests_filled:      .res 1          ; how many nests are filled this round
nest_reset_timer:  .res 1          ; counts down once all nests are filled, 0 = not running
nest_tmp:          .res 1
nest_rows:         .res 1
current_level:     .res 1

.segment "RODATA"
; x position of each nest, same coordinates as a frog standing in the nest
nest_x_pos: .byte 24, 72, 120, 168, 216

; The 2x2 tiles of a nest, row by row: first the open nest, then the closed nest
nest_tiles:
    .byte TILE_ZERO,  TILE_ZERO   ; open, top row
    .byte TILE_ZERO,  TILE_ZERO   ; open, bottom row
    .byte TILE_NEST_FILLED_TL, TILE_NEST_FILLED_TR  ; closed, top row
    .byte TILE_NEST_FILLED_BL, TILE_NEST_FILLED_BR  ; closed, bottom row

.segment "CODE"

; Draws the 2x2 tiles of the nest to nametable 0. Must run in vblank, otherwise the PPU be doing the weird stuff!
.proc write_nest_tiles
    ldx #0                      ; X = index into nest_tiles
    lda nest_filled, y
    beq :+
        ldx #4                  ; the filled tiles come after the 4 empty tiles
    :

    lda nest_x_pos, y
    lsr
    lsr
    lsr                         ; pixel x -> tile column
    clc
    adc #(NEST_TILE_ROW * 32)   ; low byte of the PPU address of the first row (high byte is $20)
    sta nest_tmp

    lda #NEST_TILE_HEIGHT
    sta nest_rows
@row:
    lda PPU_STATUS              ; reset address latch
    lda #$20
    sta PPU_VRAM_ADDRESS2
    lda nest_tmp
    sta PPU_VRAM_ADDRESS2

    lda nest_tiles, x           ; NEST_TILE_WIDTH = 2 tiles
    sta PPU_VRAM_IO
    lda nest_tiles + 1, x
    sta PPU_VRAM_IO
    inx
    inx

    lda nest_tmp                ; next tile row
    clc
    adc #32
    sta nest_tmp
    dec nest_rows
    bne @row
    rts
.endproc

; Fills tile rows 2-3 with the closed nest tiles. The open nests are drawn on top of this later
; Landing on the hedge respawns the frog
.proc draw_hedge
    lda PPU_STATUS              ; reset address latch
    lda #$20
    sta PPU_VRAM_ADDRESS2
    lda #(NEST_TILE_ROW * 32)
    sta PPU_VRAM_ADDRESS2

    ldx #16                     ; top row: 16 x (left, right) = 32 tiles
@top:
    lda #TILE_NEST_FILLED_TL
    sta PPU_VRAM_IO
    lda #TILE_NEST_FILLED_TR
    sta PPU_VRAM_IO
    dex
    bne @top

    ldx #16                     ; the PPU address is now at the start of the next row
@bottom:
    lda #TILE_NEST_FILLED_BL
    sta PPU_VRAM_IO
    lda #TILE_NEST_FILLED_BR
    sta PPU_VRAM_IO
    dex
    bne @bottom
    rts
.endproc

; Called from the NMI: draws all nests
.proc nest_nmi_upload
    ldy #(NEST_COUNT - 1)
@loop:
    jsr write_nest_tiles
    dey
    bpl @loop
    rts
.endproc

; X = player index (preserved). Call after the frog has been updated
; If the frog has landed on an empty nest: fill it and respawn the frog
; If it has landed on a nest that is already filled, or on the hedge between the nests: respawn the frog without scoring
.proc check_nest_reached
    lda froggy_state, x
    and #FROGGY_IS_MOVING
    bne @done                   ; only check when the jump is finished

    ; the frog's hitbox is the same one used for frog vs frog collisions
    lda #FROGGY_HITBOX_SIZE
    sta square_size

    lda froggy_x_pos, x
    clc
    adc #FROGGY_HITBOX_PADDING
    sta box_x

    lda froggy_y_pos, x
    clc
    adc #FROGGY_HITBOX_PADDING
    sta box_y

    lda #(NEST_Y_POS + FROGGY_HITBOX_PADDING)
    sta box2_y

    ldy #0
@find:
    lda nest_x_pos, y
    clc
    adc #FROGGY_HITBOX_PADDING
    sta box2_x

    jsr aabb                    ; carry set = frog overlaps nest y
    bcs @found
    iny
    cpy #NEST_COUNT
    bne @find

    ; not in a nest: on the top row that means we jumped into the hedge between the nests
    lda froggy_y_pos, x
    cmp #NEST_Y_POS
    beq @hedge
    rts

@hedge:
    txa                         ; keep the player index safe
    pha
    jsr play_squash_sfx
    pla
    tax
    jmp @respawn

@found:
    lda nest_filled, y
    bne @respawn                ; nest already taken

    txa
    clc
    adc #1
    sta nest_filled, y          ; remember which player filled it (the NMI draws it)
    
    txa
    pha
    lda #4 ; amount do add to score
    ldy #1 ; place in score to add to
    ; praying that x is still the player index here
    jsr add_score
    pla
    tax

    inc nests_filled
    lda nests_filled
    cmp #NEST_COUNT
    bne @respawn
    lda #NEST_RESET_DELAY       ; last nest filled: new round after a short delay
    sta nest_reset_timer

    
    ; intantly reset the player position for a fair restart 
    ldx #0
    jsr respawn_froggy
    inx 
    jsr respawn_froggy
    

@respawn:
    lda #0
    sta froggy_buffered_input, x ; drop any queued jump
    
    tya
    pha ; pushing y because I have no idea if it's being used somewhere

    jsr respawn_froggy

    pla
    tay
@done:
    rts
.endproc

; Call once per frame.
.proc update_nests
    lda nest_reset_timer
    beq @done
    dec nest_reset_timer
    bne @done
    ; give everyone hp :D
    jsr heal_everyone
    jsr reset_nests

    inc current_level
    jsr increase_log_speed
    jsr increment_car_speed
    

@done:
    rts
.endproc

; Empties all nests
.proc reset_nests
   
    lda #0
    sta nests_filled
    ldy #(NEST_COUNT - 1)
@clear:
    sta nest_filled, y
    dey
    bpl @clear
    rts
.endproc
