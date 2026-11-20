; logs
; direction moving
; length
; speed
; position

NUMBER_OF_LOGS = 5

LOG_DIRECTION_STATE = %00000001

LOG_STATE_OFFSET = 0
LOG_SPEED_OFFSET = 1
LOG_STARTING_POS_X_OFFSET = 2
LOG_STARTING_POS_Y_OFFSET = 3

.segment "ZEROPAGE"
logs_pos_x: .res NUMBER_OF_LOGS ; left most position of the log
logs_pos_y: .res NUMBER_OF_LOGS ; top most position of the log

.segment "OAM"
oam_logs: .res (NUMBER_OF_LOGS)

.segment "CODE"

.proc init_logs
    ldx #0
    @logs_loop:
        lda log_starting_pos_x, x
        sta logs_pos_x, x

        lda log_starting_pos_y, x
        sta logs_pos_y, x
        
        inx
        cpx #NUMBER_OF_LOGS
        bne @logs_loop
    
    rts
.endproc

.proc update_logs
    ldx #0 ; log loop
    @log_loop:
        lda log_state, x
        and #LOG_DIRECTION_STATE
        beq @move_left
            ; move right            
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

.proc draw_logs
    LOG_CHR_IDX = 14
    
    ldx #0 ; frog idx
    ldy #0 ; oam offset to get to the right log
    @log_draw_loop:
        lda #LOG_CHR_IDX ; get index in pattern table of log sprite
        sta oam_logs + SPR_INDEX, y

        lda logs_pos_x, x
        sta oam_logs + SPR_X, y

        lda logs_pos_y, x
        sta oam_logs + SPR_Y, y

        iny
        iny
        iny
        iny
        inx
        cpx #NUMBER_OF_LOGS
        bne @log_draw_loop

    rts
.endproc

.segment "RODATA"
; state byte 0 = direction -> 0 right, 1 left

log_state:
.byte %00000001, %00000001, %00000001, %00000001, %00000001
log_speed: 
.byte 2,         2,         2,         2,         2
log_starting_pos_x:
.byte 100,       150,       120,       80,       20
log_starting_pos_y:
.byte 100,       100,       100,       100,       100
