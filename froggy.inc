.include "spritedefs.inc"

; --- CONSTANTS --- 
FROGGY_SPEED = 2 ; speed of froggy in pixels per frame 
FROGGY_JUMP_DISTANCE = 16 ; the amount of pixels froggy moves in a single jump (must be divisible by FROGGY_SPEED)
FROGGY_SIZE = 16 ; the size of the frog, 2x2 sprite
FROGGY_HITBOX_PADDING = 2 ; hitbox is 2 pixels smaller on each side of the 16x16 sprite
FROGGY_HITBOX_SIZE = 16 - 2 *  FROGGY_HITBOX_PADDING ; size = 16x16 sprite - 2 * the FROGGY_HITBOX_PADDING on both sides
FROGGY_JUMP_ANIMATION_OFFSET = 6

; max and min postion that froggy can jump to on the screen (nes screen resolution is 256 x 240)
FROGGY_MAX_Y_POS = 240 - 16 - 1
FROGGY_MIN_Y_POS = 15
FROGGY_MAX_X_POS = 256 - 16
FROGGY_MIN_X_POS = 0

; starting positions of froggy in 1 player mode
FROGGY_START_POS_X = 112     ; in the middle of the screen
FROGGY_START_POS_Y = 208 - 1 ; at the bottom of the screen

; starting positions of frogs in 2 player mode
FROGGY_START_POS_X_P1 = 64      ; in the first quarter of the screen
FROGGY_START_POS_Y_P1 = 208 - 1 ; at the bottom of the screen
FROGGY_START_POS_X_P2 = 176     ; in the third quarter of the screen
FROGGY_START_POS_Y_P2 = 208 - 1 ; at the bottom of the screen

FROGGY_NO_LOG_TARGET = $FF ; when froggy_log_target does not have a target log idx stored, 
                           ; this value is used to indicate that 

; --- FROGGY STATE FLAGS ---
FROGGY_IS_MOVING = %00010000 ; the is moving status bit
FROGGY_IS_RETURNING_FROM_COLLISION = %00100000 ; 1 if the frog collided and is moving mback to its position from before the jump
FROGGY_IS_ON_LOG = %01000000

; the direction bits of the direction froggy is facing stored in froggy_state
FROGGY_DIRECTION_UP    = %00000001
FROGGY_DIRECTION_DOWN  = %00000010
FROGGY_DIRECTION_LEFT  = %00000100
FROGGY_DIRECTION_RIGHT = %00001000

; used to turn all directions off 
FROGGY_DIRECTION_ALL = FROGGY_DIRECTION_UP | FROGGY_DIRECTION_DOWN | FROGGY_DIRECTION_LEFT | FROGGY_DIRECTION_RIGHT

; --- FROGGY SPRITE SLOTS OAM OFFSETS ---
TOP_LEFT     = 0
BOTTOM_LEFT  = 4
TOP_RIGHT    = 8
BOTTOM_RIGHT = 12

SPRITES_PER_FROGGY = 2

FROGGY_LEFT_OFFSET = 0
FROGGY_RIGHT_OFFSET = 4

OAM_OFFSET_BETWEEN_FROGS = 8

.segment "ZEROPAGE"
froggy_x_pos:              .res 2 ; x pos of froggy
froggy_y_pos: 	           .res 2 ; y pos of froggy
froggy_moved_this_jump:    .res 2 ; the amount of pixels froggy moved since the start of the jump
froggy_input:              .res 1 ; the inputs that froggy uses to decide where to go 
                                  ; gets checked right before updating the frog so 1 variable is enough for all frogs

froggy_buffered_input:     .res 2 ; stores the direction of an input while froggy is still moving, 0 means no input was buffered
froggy_state:              .res 2 ; bit 0-3 : direction of the frog is moving
                                  ; bit 4   : is moving
                                  ; bit 5   : is returing from collision
                                  ; bit 6   : is the frog standing still on a log
                                  ; bit 7   : unused for now

froggy_log_target:         .res 2 ; stores the target log that the frog is jumping towards, 
                                  ; used for smoothly moving towards it when snapping towards the logs local 16x16 grid 
froggy_grid_origin:        .res 1 ; the 16x16 grid origin on the x axis the frog is moving on, 
                                  ; this can either just be the world grid that alligns with the world 
                                  ; or when standing on a log that logs position

froggy_self:               .res 1 ; index of the frog currently being checked in resolve_collisions_frogs (cant store in x because cant compare x with y)
froggy_spritesheet_offset: .res 1 ; 0 when idle, FROGGY_JUMP_ANIMATION_OFFSET while jumping

.segment "OAM"
oam_froggy:    .res SPRITES_PER_FROGGY * SIZE_OF_SPRITE * 2 ; 2 players

.segment "CODE"

;*****************************************************************
; UPDATE CODE
;*****************************************************************
.proc init_frogs
    lda players_amount
    cmp #1
    bne @two_player_mode_init ; initialze frogs in their 2 player mode configuration
        ; 1 player mode:
        ; set starting positions
        lda #FROGGY_START_POS_X
        sta froggy_x_pos
        lda #FROGGY_START_POS_Y
        sta froggy_y_pos

        ;let froggy face up
        lda #FROGGY_DIRECTION_UP
        sta froggy_state

        jmp @end_frogs_init
    @two_player_mode_init:
        ; 2 player mode:

        lda #FROGGY_START_POS_X_P1
        sta froggy_x_pos
        lda #FROGGY_START_POS_Y_P1
        sta froggy_y_pos

        ldx #1 ; second player
        lda #FROGGY_START_POS_X_P2
        sta froggy_x_pos, x
        lda #FROGGY_START_POS_Y_P2
        sta froggy_y_pos, x

        ;let both frogs face up
        lda #FROGGY_DIRECTION_UP
        sta froggy_state
        sta froggy_state, x

    @end_frogs_init:
    rts
.endproc

.proc update_frogs ; main update function for updating all frogs
    ldx #0
    @frogs_loop:

        txa
        pha ; push X on the stack

        jsr handle_button_input
        jsr update_position
        jsr handle_movement_on_logs
        
        pla
        tax ; retrieve X from stack
        jsr check_nest_reached
        inx
        cpx players_amount
        bne @frogs_loop

        ; after all players have updated position resolve collision between them
        jsr resolve_collisions_frogs
        jsr update_nests
        jsr handle_frog_water_collision

    rts
.endproc

.macro check_water_lane_collision       lane
    ; check if center y pos froggy is between these two values
    cmp #(lane * 8) ; smallest y value lane
    bcc :+
    cmp #(lane * 8 + LANE_HEIGHT_PIXELS) ; largest y value lane 
    bcs :+

    ; if the center of the frog is in a water lane
    jsr respawn_froggy
    jmp @next_player
    :
.endmacro

.proc handle_frog_water_collision
    ldx #0
    @frog_loop:
        
        lda froggy_state, x
        and #FROGGY_IS_MOVING
        bne @next_player ; if the frog is moving/jumping we cant fall in the water

        lda froggy_state, x
        and #FROGGY_IS_ON_LOG
        bne @next_player ; if we are standing on a log, we dont die when in the water lane

        lda froggy_y_pos, x
        clc
        adc #(FROGGY_SIZE / 2) ; set the A register to the center y pos of the frog
        check_water_lane_collision LANE0_ROW
        check_water_lane_collision LANE1_ROW
        check_water_lane_collision LANE2_ROW
        check_water_lane_collision LANE3_ROW

        @next_player:
        inx
        cpx players_amount
        bne @frog_loop

    rts
.endproc

.macro handle_directional_button_input      button, position_axis_var, edge, direction
    lda froggy_input ; get the latest input based on buffered input and if there was none the buttons pressed this frame
    and #button; check if button bit is turned on
    beq :+ ; skip  movement change if buttons is not pressed 
        lda position_axis_var, x
        cmp #edge ; check if froggy is on the edge that he is moving towards
        beq :+ ; if he is on the edge he cant move in that direction anymore, thus skip jump
            lda froggy_state, x
            ora #FROGGY_IS_MOVING ; toggle the is moving bit on
            and #<~FROGGY_DIRECTION_ALL ; turn previous direction bits off (<~ means flipping all bits at assembly time)
            ora #direction ; toggle the corresponding direction bit on
            sta froggy_state, x

            lda #0
            sta froggy_moved_this_jump, x ; reset distance of last jump

            jsr play_jump_sfx
            jsr choose_jump_frame ; pick the log we land on so we can snap towards the local log grid
    :
.endmacro

.proc handle_button_input
    lda froggy_state, x
    and #FROGGY_IS_MOVING
    bne @froggy_moving ; already moving, ignore buttons

        ; not moving first check if there was a buffered input 
        lda froggy_buffered_input, x
        beq :+ ; buffered input = 0, no buffered input
            sta froggy_input
            lda #0
            sta froggy_buffered_input, x ; reset the buffered input
            jmp @froggy_input_done
        :
        ; if there is no buffered input check if there is one pressed this frame
        lda buttons_pressed, x
        and #DPAD_MASK ; we only care about direction inputs for froggy
        sta froggy_input

        @froggy_input_done:
        jsr check_directional_buttons_inputs ; update the state of froggy based on the input

        jmp @done_with_buttons ; skip checking for buffered inputs since this frame froggy was not moving

    @froggy_moving:
    lda buttons_pressed, x ;  get the buttons pressed this frame
    and #DPAD_MASK ; only keep the DPAD button inputs
    beq @done_with_buttons ; if inputs are 0 skip overwriting an old input buffer
        sta froggy_buffered_input, x ; save the inputs to the buffer

    @done_with_buttons:

    rts
.endproc

.proc check_directional_buttons_inputs
    ; check for button inputs and modify froggy_state if one was pressed
    handle_directional_button_input PAD_UP,    froggy_y_pos, FROGGY_MIN_Y_POS, FROGGY_DIRECTION_UP
    handle_directional_button_input PAD_DOWN,  froggy_y_pos, FROGGY_MAX_Y_POS, FROGGY_DIRECTION_DOWN
    handle_directional_button_input PAD_LEFT,  froggy_x_pos, FROGGY_MIN_X_POS, FROGGY_DIRECTION_LEFT
    handle_directional_button_input PAD_RIGHT, froggy_x_pos, FROGGY_MAX_X_POS, FROGGY_DIRECTION_RIGHT
    rts
.endproc

.proc resolve_collisions_frogs
    ldx #0 ; frog index

    @frog_loop:
        ldy #0 ; the other frogs

        stx froggy_self

        lda froggy_state, x
        and #(FROGGY_IS_MOVING)
        beq @skip_frog ; skip collision check if we are not moving

        lda froggy_state, x
        and #(FROGGY_IS_RETURNING_FROM_COLLISION)
        bne @skip_frog ; skip collision check if we are already moving to our original position
        
        @other_frog_loop:
            cpy froggy_self
            beq @skip_other_frog ; if x == y skip, do not check collision against yourself

            ; check frog y with frog x

            ; setup parameters for aabb hittest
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

            lda froggy_x_pos, y
            clc
            adc #FROGGY_HITBOX_PADDING
            sta box2_x

            lda froggy_y_pos, y
            clc
            adc #FROGGY_HITBOX_PADDING
            sta box2_y

            jsr aabb ; result is in carry flag
            bcc @skip_other_frog
            
            jsr is_frog_ahead ; checks if the other frog is in front of the direction I am facing
            bcs @skip_other_frog

            lda froggy_state, y
            and #FROGGY_IS_MOVING
            beq @bounce ; bounce back if we collided with a non moving frog

            ; check if we are coming from different directions and jumping to the same square 
            ; the frog that has jumped further is allowed to continue the one with the shorter jump needs to bounce back
            lda froggy_moved_this_jump, y ; y are the other frogs
            cmp froggy_moved_this_jump, x ; x is the frog we are checking to bounce back
            ; moved frog x - moved frog y >= 0 -> C = 0 
            ; we only bounce back frog x if he jumped a shorter distance then frog y
            bcc @skip_other_frog

            @bounce:
                ; if he is ahead, then we jumped into him so we return to where we started jump
                lda froggy_state, x
                ora #FROGGY_IS_RETURNING_FROM_COLLISION ; flip the is_returning_from_collision bit on
                sta froggy_state, x
                jsr play_bump_sfx

                jmp @skip_frog ; froggy has found a collision no need to check other frogs 

            @skip_other_frog:
            iny
            cpy players_amount
            beq :+
                jmp @other_frog_loop
        :
        @skip_frog:
        inx
        cpx players_amount
        beq :+
            jmp @frog_loop
    :
    rts
.endproc

.macro check_collision_direction      direction, axis_var, frog_idx_front, frog_idx_back ; front frog is frog that is closest to the origin
    lda froggy_state, x
    and #direction
    beq :+ ; skip if not moving in this direction
        lda axis_var, frog_idx_front
        cmp axis_var, frog_idx_back ; front - back, C = 0 if frog_idx_front < frog_idx_back
        rts
    :
.endmac

.proc is_frog_ahead ;  result in carry, C = 0 frog was ahead, C = 1 frog not ahead
    ; x is frog that caused collision, y is frog that got collided into
    check_collision_direction FROGGY_DIRECTION_UP   , froggy_y_pos, y, x ; when moving up the other frog(y) should be closer to the origin
    check_collision_direction FROGGY_DIRECTION_DOWN , froggy_y_pos, x, y ; when moving down the frog that caused collsion should be closest to the origin
    check_collision_direction FROGGY_DIRECTION_LEFT , froggy_x_pos, y, x
    check_collision_direction FROGGY_DIRECTION_RIGHT, froggy_x_pos, x, y
    sec
    rts
.endproc

.proc respawn_froggy ; store player idx in X to select which froggy gets killed, in 1 player mode this is not necessary
    lda players_amount
    cmp #1 
    bne two_player_mode_respawn
        ; 1 player mode
        lda #FROGGY_START_POS_X
        sta froggy_x_pos
        lda #FROGGY_START_POS_Y
        sta froggy_y_pos
 
        jmp end_respawn_pos
    two_player_mode_respawn:
        cpx #0 ; 0 = first froggy
        bne respawn_second_frog
            lda #FROGGY_START_POS_X_P1
            sta froggy_x_pos, x
            lda #FROGGY_START_POS_Y_P1
            sta froggy_y_pos, x
            jmp end_respawn_pos

        respawn_second_frog:
            lda #FROGGY_START_POS_X_P2
            sta froggy_x_pos, x
            lda #FROGGY_START_POS_Y_P2
            sta froggy_y_pos, x
        
    end_respawn_pos:

    ; let froggy face up
    lda #FROGGY_DIRECTION_UP
    sta froggy_state, x

    rts
.endproc

.proc update_position
    lda froggy_state, x
    and #FROGGY_IS_MOVING
    beq @skip_movement_update ; froggy is not moving
    
    ; store the direction state we will move in the Y register (opposite when returning from a collision)
    lda froggy_state, x
    tay ; save our direction state to y so we are not modifying our actual direction
        ; when moving flipping our direction to move backwards
    and #FROGGY_IS_RETURNING_FROM_COLLISION
    beq @skip_direction_flip
        ; if we are returning from a collision, move backwards until we are at the starting position from our jump
        lda froggy_state, x
        and #(FROGGY_DIRECTION_LEFT | FROGGY_DIRECTION_RIGHT)
        beq :+
            eor #(FROGGY_DIRECTION_LEFT | FROGGY_DIRECTION_RIGHT) ; flip the direction bits
            tay ; save the flipped direction state in y
        :

        lda froggy_state, x
        and #(FROGGY_DIRECTION_UP | FROGGY_DIRECTION_DOWN)
        beq :+
            eor #(FROGGY_DIRECTION_UP | FROGGY_DIRECTION_DOWN) ; flip the direction bits
            tay ; save the flipped direction state in y
        :
    @skip_direction_flip:
    
    tya ; get the direction we are moving in that we saved in Y
    and #FROGGY_DIRECTION_UP
    beq :+
        lda froggy_y_pos, x ; get the previous pos
        sec
        sbc #FROGGY_SPEED
        sta froggy_y_pos, x ; save the new position
    :
    
    tya ; get the direction we are moving in that we saved in Y
    and #FROGGY_DIRECTION_DOWN
    beq :+
        lda froggy_y_pos, x ; get the previous pos
        clc
        adc #FROGGY_SPEED
        sta froggy_y_pos, x ; save the new position
    :
    
    tya ; get the direction we are moving in that we saved in Y
    and #FROGGY_DIRECTION_LEFT
    beq :+
        lda froggy_x_pos, x ; get the previous pos
        sec
        sbc #FROGGY_SPEED
        sta froggy_x_pos, x ; save the new position
    :
    
    tya ; get the direction we are moving in that we saved in Y
    and #FROGGY_DIRECTION_RIGHT
    beq :+
        lda froggy_x_pos, x ; get the previous pos
        clc
        adc #FROGGY_SPEED
        sta froggy_x_pos, x ; save the new position
    :


    lda froggy_state, x
    and #FROGGY_IS_RETURNING_FROM_COLLISION
    bne @subtract_distance
        ; add distance too froggy_moved_this_jump
        lda froggy_moved_this_jump, x
        clc 
        adc #FROGGY_SPEED
        sta froggy_moved_this_jump, x

        cmp #FROGGY_JUMP_DISTANCE 
        bne :+
            ; if we completed the full jump turn of the state flags is_moving and returning_from_collision
            lda froggy_state, x
            and #<~(FROGGY_IS_MOVING | FROGGY_IS_RETURNING_FROM_COLLISION) ; <~ means flip all bits at assembly time
            sta froggy_state, x
        :
        jmp @distance_done
    @subtract_distance:
        ; subtract distance too froggy_moved_this_jump because we are returnig from a collision and are moving backwards
        lda froggy_moved_this_jump, x
        sec
        sbc #FROGGY_SPEED
        sta froggy_moved_this_jump, x

        cmp #0
        bne :+
            ; if the distance moved this jump is 0 this means we return to our original position
            ; so we can turn of the state flags is_moving and returning_from_collision
            lda froggy_state, x
            and #<~(FROGGY_IS_MOVING | FROGGY_IS_RETURNING_FROM_COLLISION) ; <~ means flip all bits at assembly time
            sta froggy_state, x
        :
    @distance_done:

    @skip_movement_update:
    rts
.endproc

.proc handle_movement_on_logs
    ; x is frog idx
    ; y is log idx


    lda froggy_state, x
    and #FROGGY_IS_MOVING
    bne @skip_grid_origin_update
        ; if we are not moving we set the froggy_log_target as the log we are standing on (or no log if we are on ground)
        lda froggy_x_pos, x
        clc
        adc #(FROGGY_SIZE / 2) ; add half the width to get the center of the frog
        sta box_x
        lda froggy_y_pos, x
        clc
        adc #(FROGGY_SIZE / 2) ; add half the height to get the center of the frog
        sta box_y

        ; use the collision paramters for our specialized collision check for the logs
        ; logs can wrap around the screen so the coordinates of the log dont make sense anymore with the point_in_rect collision
        jsr is_point_in_log ; Y register is FROGGY_NO_LOG_TARGET if no log is found, otherwise it is the log idx
        tya ; to check if it is not FROGGY_NO_LOG_TARGET, still keep the log idx in Y aswell
        sta froggy_log_target, x
    @skip_grid_origin_update:

    ldy froggy_log_target, x
    cpy #FROGGY_NO_LOG_TARGET
    beq @world_grid
        ; if we are moving towards a target log use that logs grid

        lda froggy_state, x
        ora #FROGGY_IS_ON_LOG
        sta froggy_state, x ; turn the is FROGGY_IS_ON_LOG state on

        lda log_state, y
        and #LOG_DIRECTION_STATE ; 1 = right, 0 = left
        beq @left
            ; moving right
            lda froggy_x_pos, x
            clc
            adc log_speed, y
            jmp @store_x_pos
        @left:
            ;moving left
            lda froggy_x_pos, x
            sec
            sbc log_speed, y
        @store_x_pos:
        sta froggy_x_pos, x

        lda logs_pos_x, y
        jsr snap_to_grid
        rts

    @world_grid:
        lda froggy_state, x
        and #<(~FROGGY_IS_ON_LOG)
        sta froggy_state, x ; turn the FROGGY_IS_ON_LOG state off
        lda #0
        jsr snap_to_grid
    rts
.endproc

; store where the grid starts on the x axis in the A register
.proc snap_to_grid
    sta froggy_grid_origin

    lda froggy_state, x
    and #FROGGY_IS_MOVING
    beq @snap
        ; if we are moving
        lda froggy_state, x
        and #(FROGGY_DIRECTION_LEFT | FROGGY_DIRECTION_RIGHT)
        bne @done

    @snap:
        ; if we are standing still we snap towards the landing position
        lda froggy_x_pos, x
        sec
        sbc froggy_grid_origin
        and #%00001111 ; distance past a grid line (modulus 16, grid is 16x16)
        beq @done ; if we are already standing on a grid line we dont need to move towards it anymore
        cmp #(FROGGY_JUMP_DISTANCE / 2) ; half the grid on which the frog moves
        ; based on which grid line is closer inc/dec towards that grid line
        ; worst case this takes 8 frames which is the time it takes for the frog to make a jump (DISTANCE 16 / SPEED 2 = FRAMES 8)
        bcs @right
            ; closer towards the grid line on the left, move towards there
            dec froggy_x_pos, x
            rts
        @right:
            ; closer towards the grid line on the right, move towards there
            inc froggy_x_pos, x

    @done:
    rts
.endproc

.proc choose_jump_frame
    lda froggy_state, x
    and #(FROGGY_DIRECTION_LEFT | FROGGY_DIRECTION_RIGHT)
    bne @done ; if we are moving sideways we cannot land on a log or jump of a log so our froggy_grid_origin also cant change


    ; set up input parameters for is_point_in_log
    lda froggy_x_pos, x
    clc
    adc #(FROGGY_SIZE / 2)
    sta box_x ; center of the frog (does not change in a vertical jump)
    
    lda froggy_state, x
    and #FROGGY_DIRECTION_UP
    beq @down
        ; moving up
        lda froggy_y_pos, x
        sec
        sbc #(FROGGY_JUMP_DISTANCE - FROGGY_SIZE / 2) ; calculate the center of the frog where it will land after the jump
        jmp @set_y_parameter
    @down:
        ; moving down
        lda froggy_y_pos, x 
        clc
        adc #(FROGGY_JUMP_DISTANCE + FROGGY_SIZE / 2) ; calculate the center of the frog where it will land after the jump
    @set_y_parameter:
    sta box_y ; store the landing y coordinate in the input parameter

    jsr is_point_in_log ; the y register will now contain the log idx of the log where out landing position will be after the jump
    tya
    sta froggy_log_target, x ; store the target log that the frog is jump towards

    @done:
    rts
.endproc

;*****************************************************************
; DRAWING CODE
;*****************************************************************
.proc draw_frogs
    jsr update_sprite_directions ; let the sprites face in the correct diretion based on froggy_state flags

    ldx #0 ; froggy index
    ldy #0 ; oam offset of frogs
    @froggy_position_draw_loop:
        ; store the the position values to the OAM

        lda froggy_x_pos, x ; get this froggy x pos
        sta oam_froggy + FROGGY_LEFT_OFFSET  + SPR_X, y ; put into left sprite
        clc
        adc #8 ; offset right sprite by 8 pixels
        sta oam_froggy + FROGGY_RIGHT_OFFSET + SPR_X, y ; put into right sprite

        lda froggy_y_pos, x ; get this froggy y pos
        sta oam_froggy + FROGGY_LEFT_OFFSET  + SPR_Y, y ; put into left sprite
        sta oam_froggy + FROGGY_RIGHT_OFFSET + SPR_Y, y ; put into right sprite

        ; go to the next froggy by updating the OAM offset and the player index
        tya
        clc
        adc #OAM_OFFSET_BETWEEN_FROGS
        tay

        inx
        cpx players_amount
        bne @froggy_position_draw_loop
    rts
.endproc


; slot      = which corner of the 2x2 sprite
; tile_idx  = what tile to use from the sprite table
; attribute = what sprite attributes to use (fliping etc)
.macro set_froggy_sprite_slot      slot, tile_idx, attribute 
    lda #tile_idx
    clc
    adc froggy_spritesheet_offset      ; idle or jump pose
    sta oam_froggy + slot + SPR_INDEX, y
    txa            ; player index is the pallete
    ora #attribute ; add the flip bits
    sta oam_froggy + slot + SPR_ATTRIBUTES, y
.endmacro

.proc update_sprite_directions
    ; TODO: check if we can create an init for the tile_idx
    
    FACING_UP_IDX = $01
    FACING_RIGHT_BOTTOM_IDX = $03
    FACING_RIGHT_TOP_IDX = $05

    TOP_LEFT_FACING_UP_IDX       = 0
    BOTTOM_LEFT_FACING_UP_IDX    = 1
    TOP_LEFT_FACING_RIGHT_IDX    = 2
    BOTTOM_LEFT_FACING_RIGHT_IDX = 3

    ldx #0
    ldy #0
    @froggy_look_loop:
        ; Oleg's code; pick idle or jump pose for this frog
        lda froggy_state, x
        and #FROGGY_IS_MOVING

        beq :+
            lda #FROGGY_JUMP_ANIMATION_OFFSET
        :
        sta froggy_spritesheet_offset

        ; Jens' code
        lda #FROGGY_IS_RETURNING_FROM_COLLISION
        and froggy_state, x
        beq :+ 
            jmp @end_look_this_player
        :

        lda froggy_state, x
        and #FROGGY_DIRECTION_UP
        beq :+
            set_froggy_sprite_slot FROGGY_LEFT_OFFSET,  FACING_UP_IDX, 0
            set_froggy_sprite_slot FROGGY_RIGHT_OFFSET, FACING_UP_IDX, AFLAG_FLIP_X

            jmp @end_look_this_player
        :

        lda froggy_state, x
        and #FROGGY_DIRECTION_DOWN
        beq :+
            set_froggy_sprite_slot FROGGY_LEFT_OFFSET,  FACING_UP_IDX, AFLAG_FLIP_Y
            set_froggy_sprite_slot FROGGY_RIGHT_OFFSET, FACING_UP_IDX, AFLAG_FLIP_Y | AFLAG_FLIP_X

            jmp @end_look_this_player
        :

        lda froggy_state, x
        and #FROGGY_DIRECTION_LEFT
        beq :+
            set_froggy_sprite_slot FROGGY_LEFT_OFFSET,  FACING_RIGHT_TOP_IDX,    AFLAG_FLIP_X
            set_froggy_sprite_slot FROGGY_RIGHT_OFFSET, FACING_RIGHT_BOTTOM_IDX, AFLAG_FLIP_X
            
            jmp @end_look_this_player
        :

        lda froggy_state, x
        and #FROGGY_DIRECTION_RIGHT
        beq :+
            set_froggy_sprite_slot FROGGY_LEFT_OFFSET,  FACING_RIGHT_BOTTOM_IDX, 0
            set_froggy_sprite_slot FROGGY_RIGHT_OFFSET, FACING_RIGHT_TOP_IDX,    0

            jmp @end_look_this_player
        :
        
        @end_look_this_player:

        tya
        clc
        adc #OAM_OFFSET_BETWEEN_FROGS
        tay

        inx
        cpx players_amount
        beq :+ 
            jmp @froggy_look_loop
        :

    rts
.endproc
