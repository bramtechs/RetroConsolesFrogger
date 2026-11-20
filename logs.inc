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

LOG_OAM_OFFSET_PER_META_LOG = 16
.segment "ZEROPAGE"
logs_pos_x: .res NUMBER_OF_LOGS ; left most position of the log
logs_pos_y: .res NUMBER_OF_LOGS ; top most position of the log

.segment "OAM"
oam_logs: .res (NUMBER_OF_LOGS * 4) ; each log tile is a 2x2 sprite so 4 sprites per log tile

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

.macro draw_log_tile        tile, x_offset, y_offset
    lda #LOG_CHR_IDX ; get index in pattern table of log sprite
    sta oam_logs + SPR_INDEX + 4 * tile, y

    lda logs_pos_x, x
    clc
    adc #x_offset
    sta oam_logs + SPR_X + 4 * tile, y

    lda logs_pos_y, x
    clc
    adc #y_offset
    sta oam_logs + SPR_Y + 4 * tile, y

.endmacro

.proc draw_logs
    LOG_CHR_IDX = 14
    
    LOG_TOP_LEFT     = 0
    LOG_TOP_RIGHT    = 1
    LOG_BOTTOM_LEFT  = 2
    LOG_BOTTOM_RIGHT = 3

    ldx #0 ; log idx (larger logs are made up of 2x2 tile logs)
    ldy #0 ; oam offset per log tile
    @log_draw_loop:

        draw_log_tile LOG_TOP_LEFT    , 0, 0
        draw_log_tile LOG_TOP_RIGHT   , 8, 0
        draw_log_tile LOG_BOTTOM_LEFT , 0, 8
        draw_log_tile LOG_BOTTOM_RIGHT, 8, 8

        tya
        clc
        adc #LOG_OAM_OFFSET_PER_META_LOG 
        tay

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
.byte 100,       116,       132,       20,       36
log_starting_pos_y:
.byte 80,        80,        80,        96,        96
