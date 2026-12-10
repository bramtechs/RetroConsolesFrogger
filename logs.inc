NUMBER_OF_LOGS = 8


LOG_DIRECTION_STATE = %00000001   ; bit 1 set = right, bit 1 clear = left

; positions of log and water tiles in nametable 
LOG_TOP_L0      = $60   ; water + start of the rounded cap 
LOG_TOP_L1      = $68   ; end of the cap + start of body
LOG_BOTTOM_L0   = $70
LOG_BOTTOM_L1   = $78
LOG_TOP_R1      = $80   ; end of body + start of the right cap
LOG_TOP_R0      = $88   ; end of the right cap + water
LOG_BOTTOM_R1   = $90
LOG_BOTTOM_R0   = $98
LOG_TOP_BODY    = $A0
LOG_BOTTOM_BODY = $B0

LOG_HEIGHT = 16
STARTING_SPEED_LOGS = 1

; PPU addresses
PPUADDR = $2006
PPUDATA = $2007
PPUSTATUS = $2002

.segment "ZEROPAGE"
logs_pos_x:  .res NUMBER_OF_LOGS  ; left most pixel of the log
logs_pos_y:  .res NUMBER_OF_LOGS  ; top most pixel (not used for drawing, is for collisions)

; variables used for drawing the log
log_collumn:  .res 1
log_shift:    .res 1
log_length:   .res 1
log_offset:   .res 1
tile_top:     .res 1
tile_bottom:  .res 1
body_collumn: .res 1
body_count:   .res 1


.segment "CODE"

.proc init_logs
    ldx #0
    @logs_loop:
        lda log_starting_pos_x, x
        sta logs_pos_x, x

        lda log_starting_pos_y, x
        sta logs_pos_y, x

        lda #STARTING_SPEED_LOGS
        sta log_speed, x
        
        lda log_starting_state, x
        sta log_state, x

        lda log_starting_lane_offset, x
        sta log_lane_offset, x

        lda log_starting_units, x
        sta log_units, x

        inx
        cpx #NUMBER_OF_LOGS
        bne @logs_loop
    rts
.endproc


.proc update_logs ; Moves every log by its speed. state bit 0: 1 = right, 0 = left.
    ldx #0
    @log_loop:
        lda log_state, x
        and #LOG_DIRECTION_STATE
        beq @move_left
            lda logs_pos_x, x
            clc
            adc log_speed, x
            sta logs_pos_x, x
            jmp @end_pos_update
        @move_left:
            lda logs_pos_x, x
            sec
            sbc log_speed, x
            sta logs_pos_x, x
        @end_pos_update:

        inx
        cpx #NUMBER_OF_LOGS
        bne @log_loop
    rts
.endproc

.proc put_tile_pair
    and #31
    clc
    adc log_offset
    tay
    lda tile_top
    sta water_lane_rows, y

    tya
    clc
    adc #32                     ; bottom row is the next 32 bytes
    tay
    lda tile_bottom
    sta water_lane_rows, y
    rts
.endproc

.macro put_edge top_base, bottom_base ; save the colum where you want to draw in A register.
    pha
    ; get the correct tile for the edge by adding the pixel shift to the top_base adress in the nametable
    lda #top_base
    clc
    adc log_shift
    sta tile_top

    lda #bottom_base
    clc
    adc log_shift
    sta tile_bottom

    pla
    jsr put_tile_pair ; actually write to lane_rows BSS that will be written to PPU at NMI
.endmacro

.proc draw_logs
    ldx #0 ; log index
    @log_loop:
        
        ; get the log_shift, this is the amount of pixels the log is shifted along a single tile
        ; the same as modulus 8
        lda logs_pos_x, x
        and #%00000111
        sta log_shift

        ; get the column the log tiles need to be drawn at
        ; done by dividing the pos by 8 (3 * lsr)
        lda logs_pos_x, x
        lsr
        lsr
        lsr
        sta log_collumn

        ; get the length of the log in the amount of tiles it takes
        ; done by multiplying by 2 because log units are 2x2 tiles
        lda log_units, x
        asl
        sta log_length ; length in tiles (units * 2)

        ; get the log lane 
        lda log_lane_offset, x
        sta log_offset

        ; ----- left edge: tile 0 -----
        ; the left most part
        lda log_collumn
        put_edge LOG_TOP_L0, LOG_BOTTOM_L0

        ; the second collumn from the left
        lda log_collumn
        clc
        adc #1
        put_edge LOG_TOP_L1, LOG_BOTTOM_L1

        ; ----- body: tiles 1 .. n-1 (n-1 tiles) -----
        lda #LOG_TOP_BODY
        clc
        adc log_shift
        sta tile_top

        lda #LOG_BOTTOM_BODY
        clc
        adc log_shift
        sta tile_bottom

        lda log_collumn
        clc
        adc #2 ; body starts two tiles after the start of the log (first 2 are the caps of the log)
        sta body_collumn

        lda log_length
        sec
        sbc #3
        sta body_count

        ; apply the body tiles to the whole body
        @body:
            lda body_collumn
            jsr put_tile_pair
            inc body_collumn
            dec body_count
            bne @body

        ; ----- right edge: tile n -----
        lda log_collumn
        clc
        adc log_length
        sec 
        sbc #1
        put_edge LOG_TOP_R0, LOG_BOTTOM_R0
        lda log_collumn
        clc
        adc log_length
        put_edge LOG_TOP_R1, LOG_BOTTOM_R1

        ; check loop condition
        inx
        cpx #NUMBER_OF_LOGS
        beq :+
            jmp @log_loop
        :
    rts
.endproc

.proc increase_log_speed
    ;todo document
    lda current_level
    and #%00000011 
    cmp #1
    beq @speed_up_uneven_logs

    and #%00000011
    cmp #3
    beq @speed_up_even_logs

    jmp @skip_speedup

    @speed_up_even_logs:
        ldx #0
        jmp @log_loop
    @speed_up_uneven_logs:
        ldx #2

    @log_loop:
        ; incerement by 2 to only update even or uneven 

        inc log_speed, x 
        inx
        inc log_speed, x 
        inx
        inx
        inx

        cpx #NUMBER_OF_LOGS
        bcc @log_loop 

    @skip_speedup:
    rts
.endproc

.segment "BSS" 
; --- data for the logs ---

; state bit 0: 0 = move left, 1 = move right
log_state:
.res NUMBER_OF_LOGS

log_speed:
.res NUMBER_OF_LOGS


log_lane_offset: ; lane index * 64 (offset into lane_rows, must be multiple of 64)
.res NUMBER_OF_LOGS

log_units: ; length in 16px units, minimum 2
.res NUMBER_OF_LOGS



.segment "RODATA"

log_starting_state:
.byte %00000000, %00000000, %00000001, %00000001, %00000000, %00000000, %00000001, %00000001

log_starting_pos_x:
.byte 8 ,88, 168, 58, 123, 67, 42, 180

log_starting_pos_y: ; must equal lane nametable row * 8
.byte 32 ,32 ,48, 48, 64, 64, 80, 80

log_starting_units:
.byte 3, 3, 2, 3, 4, 2, 5, 2

log_starting_lane_offset:
.byte 0, 0, 64, 64, 128, 128, 192, 192
