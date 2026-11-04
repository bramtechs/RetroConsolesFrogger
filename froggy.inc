; --- CONSTANTS --- 
FROGGY_SPEED = 2 ; speed of the frog in pixels per frame 
FROGGY_JUMP_DISTANCE = 16 ; the amount of pixels the frog moves in a single jump (must be divisible by FROGGY_SPEED)

; max and min postion that the frog can jump to on the screen (nes screen resolution is 256 x 240)
FROGGEY_MAX_Y_POS = 240 - 16
FROGGEY_MIN_Y_POS = 0
FROGGEY_MAX_X_POS = 256 - 16
FROGGEY_MIN_X_POS = 0

; --- FROGGY STATE FLAGS ---
FROGGY_IS_MOVING     = %00000001 ; the is moving status bit

; the direction bits of the direction froggy is facing stored in froggy_state
FROGGY_DIRECTION_UP    = %00000010 
FROGGY_DIRECTION_DOWN  = %00000100 
FROGGY_DIRECTION_LEFT  = %00001000 
FROGGY_DIRECTION_RIGHT = %00010000 

; used to turn all directions off 
FROGGY_DIRECTION_ALL = FROGGY_DIRECTION_UP | FROGGY_DIRECTION_DOWN | FROGGY_DIRECTION_LEFT | FROGGY_DIRECTION_RIGHT

.segment "ZEROPAGE"
current_froggy:         .res 1 ; determines which frog gets modified 0 = player 1  1 = player 2
froggy_x_pos:           .res 2 ; x pos of froggy
froggy_y_pos: 	        .res 2 ; y pos of froggy
froggy_moved_this_jump: .res 2 ; the amount of pixels the frog moved since the start of the jump
froggy_buffered_input:  .res 2 ; stores the direction of an input while the frog is still moving, 0 means no input was buffered
froggy_state:           .res 2 ; bit 0   : is moving
                               ; bit 1-4 : direction moving 
                               ; bit 5-7 : unused for now
froggy_input:           .res 1 ; the inputs that the frog uses to decide where to go (not specific per frog)

.segment "OAM"
oam_frog:    .res (4 * 4) ; 4 attribute bytes * 4 sprites
oam_frog_p2: .res (4 * 4) ; 4 attribute bytes * 4 sprites

.segment "CODE"

;*****************************************************************
; UPDATE CODE
;*****************************************************************
.proc init_froggy
    ; TODO seperate init for frogs
    ldx #0
    init_froggy_loop:
        lda #112 ; x starting pos frog
        sta froggy_x_pos, x
        lda #208 ; y starting pos frog
        sta froggy_y_pos, x

        ; set the starting direction of the frog 
        lda #FROGGY_DIRECTION_UP
        sta froggy_state, x

        inx

        lda #160 ; x starting pos frog
        sta froggy_x_pos, x
        lda #208 ; y starting pos frog
        sta froggy_y_pos, x

        ; set the starting direction of the frog 
        lda #FROGGY_DIRECTION_UP
        sta froggy_state, x

    rts
.endproc

.proc update_all_froggies
    ldx #0
    frogs_loop:
        stx current_froggy
        jsr update_froggy ; update frog that has been stored in current_froggy
        ldx current_froggy
        inx
        cpx players_amount
        bne frogs_loop

    rts
.endproc

.proc update_froggy
    lda froggy_state, x
    and #FROGGY_IS_MOVING
    bne froggy_moving   ; already moving, ignore buttons

        ; not moving first check if there was a buffered input 
        lda froggy_buffered_input, x
        cmp #0
        beq :+ ; buffered input = 0, no buffered input
            sta froggy_input
            lda #0
            sta froggy_buffered_input, x ; reset the buffered input
            jmp froggy_input_done
        :
        ; if there is no buffered input check if there is one pressed this frame
        lda buttons_pressed, x
        and #DPAD_MASK ; we only care about direction inputs for froggy
        sta froggy_input

        froggy_input_done:
       
        
        jsr check_buttons_inputs
        jmp done_with_buttons ; skip checking for buffered inputs since this frame the frog was not moving

    froggy_moving:
    lda buttons_pressed, x ;  get the buttons pressed this frame
    and #DPAD_MASK ; only keep the DPAD button inputs
    beq done_with_buttons ; if inputs are 0 skip overwriting an old input buffer
        sta froggy_buffered_input, x ; save the inputs to the buffer

    done_with_buttons:
    jsr update_position
    rts
.endproc

.proc kill_froggy
    jsr init_froggy
    ; TODO do more stuff here
    rts
.endproc

.macro handle_button_input      button, position_axis_var, edge, direction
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
    :
.endmacro

.proc check_buttons_inputs
    ; check for button inputs and modify the froggy state if one was pressed
    handle_button_input PAD_UP,    froggy_y_pos, FROGGEY_MIN_Y_POS, FROGGY_DIRECTION_UP
    handle_button_input PAD_DOWN,  froggy_y_pos, FROGGEY_MAX_Y_POS, FROGGY_DIRECTION_DOWN
    handle_button_input PAD_LEFT,  froggy_x_pos, FROGGEY_MIN_X_POS, FROGGY_DIRECTION_LEFT
    handle_button_input PAD_RIGHT, froggy_x_pos, FROGGEY_MAX_X_POS, FROGGY_DIRECTION_RIGHT
    rts
.endproc

.proc update_position
    lda froggy_state, x ; get the frog state
    and #FROGGY_IS_MOVING
    beq skip_movement_update ; froggy is not moving

    lda froggy_state, x ; get the frog state
    and #FROGGY_DIRECTION_UP
    beq :+
        lda froggy_y_pos, x ; get the previous pos
        sec
        sbc #FROGGY_SPEED
        sta froggy_y_pos, x; save the new position
    :
    
    lda froggy_state, x ; get the frog state
    and #FROGGY_DIRECTION_DOWN
    beq :+
        lda froggy_y_pos, x ; get the previous pos
        clc
        adc #FROGGY_SPEED
        sta froggy_y_pos, x; save the new position
    :
    
    lda froggy_state, x ; get the frog state
    and #FROGGY_DIRECTION_LEFT
    beq :+
        lda froggy_x_pos, x; get the previous pos
        sec
        sbc #FROGGY_SPEED
        sta froggy_x_pos, x; save the new position
    :
    
    lda froggy_state, x ; get the frog state
    and #FROGGY_DIRECTION_RIGHT
    beq :+
        lda froggy_x_pos, x; get the previous pos
        clc
        adc #FROGGY_SPEED
        sta froggy_x_pos, x; save the new position
    :

    lda froggy_moved_this_jump, x
    clc 
    adc #FROGGY_SPEED
    sta froggy_moved_this_jump, x
    cmp #FROGGY_JUMP_DISTANCE
    bcc :+
        lda froggy_state, x
        and #<~FROGGY_IS_MOVING ; <~ means flip all bits at assembly time
        sta froggy_state, x
    :

    skip_movement_update:
    rts
.endproc


;*****************************************************************
; DRAWING CODE
;*****************************************************************
.proc draw_froggy
    jsr froggy_look ; let the sprites face in the correct diretion based on froggy_state flags

    ; 0 = TOP_LEFT, 2 = TOP_RIGHT
    ; 1 = BOTTOM_LEFT, 3 = BOTTOM_RIGHT
    ; store the the position values to the OAM
    
    ldx #0

    lda froggy_x_pos ; first the two left most sprites
    store_sprite_at oam_frog + 0, SPR_X  
    store_sprite_at oam_frog + 1, SPR_X 
    clc
    adc #8 ; then the right most sprites which are 8 pixels to the right
    store_sprite_at oam_frog + 2, SPR_X
    store_sprite_at oam_frog + 3, SPR_X

    lda froggy_y_pos ; first the top most sprites
    store_sprite_at oam_frog + 0, SPR_Y
    store_sprite_at oam_frog + 2, SPR_Y
    clc
    adc #8 ; then the bottom most sprites which are 8 pixels to the bottom
    store_sprite_at oam_frog + 1, SPR_Y
    store_sprite_at oam_frog + 3, SPR_Y


    inx; then second player 
    

    lda froggy_x_pos, x ; first the two left most sprites
    store_sprite_at oam_frog + 4 + 0, SPR_X  
    store_sprite_at oam_frog + 4 + 1, SPR_X 
    clc
    adc #8 ; then the right most sprites which are 8 pixels to the right
    store_sprite_at oam_frog + 4 + 2, SPR_X
    store_sprite_at oam_frog + 4 + 3, SPR_X

    lda froggy_y_pos, x ; first the top most sprites
    store_sprite_at oam_frog + 4 + 0, SPR_Y
    store_sprite_at oam_frog + 4 + 2, SPR_Y
    clc
    adc #8 ; then the bottom most sprites which are 8 pixels to the bottom
    store_sprite_at oam_frog + 4 + 1, SPR_Y
    store_sprite_at oam_frog + 4 + 3, SPR_Y

    rts
.endproc

.proc froggy_look
    ; 0 = TOP_LEFT, 2 = TOP_RIGHT
    ; 1 = BOTTOM_LEFT, 3 = BOTTOM_RIGHT
    ldx #0

    lda froggy_state
    and #FROGGY_DIRECTION_UP
    beq :+
        store_sprite_at oam_frog + 0, SPR_PATTERN, #0
	    store_sprite_at oam_frog + 0, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 1, SPR_PATTERN, #1
	    store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 2, SPR_PATTERN, #0
	    store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 3, SPR_PATTERN, #1
	    store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #AFLAG_FLIP_X
        jmp look_p2
    :

    lda froggy_state
    and #FROGGY_DIRECTION_DOWN
    beq :+
        store_sprite_at oam_frog + 0, SPR_PATTERN, #1
        store_sprite_at oam_frog + 0, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

        store_sprite_at oam_frog + 1, SPR_PATTERN, #0
        store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

        store_sprite_at oam_frog + 2, SPR_PATTERN, #1
        store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #(AFLAG_FLIP_Y | AFLAG_FLIP_X)

        store_sprite_at oam_frog + 3, SPR_PATTERN, #0
        store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_Y | AFLAG_FLIP_X)
        jmp look_p2
    :

    lda froggy_state
    and #FROGGY_DIRECTION_LEFT
    beq :+
        store_sprite_at oam_frog + 0, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 0, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 1, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)

	    store_sprite_at oam_frog + 2, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 3, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)
        jmp look_p2
    :

    lda froggy_state
    and #FROGGY_DIRECTION_RIGHT
    beq :+
        store_sprite_at oam_frog + 0, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 0, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 1, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

	    store_sprite_at oam_frog + 2, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 3, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #AFLAG_FLIP_Y
        jmp look_p2
    :

    look_p2:

    inx


    lda froggy_state, x
    and #FROGGY_DIRECTION_UP
    beq :+
        store_sprite_at oam_frog + 4 + 0, SPR_PATTERN, #0
	    store_sprite_at oam_frog + 4 + 0, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 4 + 1, SPR_PATTERN, #1
	    store_sprite_at oam_frog + 4 + 1, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 4 + 2, SPR_PATTERN, #0
	    store_sprite_at oam_frog + 4 + 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 4 + 3, SPR_PATTERN, #1
	    store_sprite_at oam_frog + 4 + 3, SPR_ATTRIBUTES, #AFLAG_FLIP_X
        rts
    :

    lda froggy_state, x
    and #FROGGY_DIRECTION_DOWN
    beq :+
        store_sprite_at oam_frog + 4 + 0, SPR_PATTERN, #1
        store_sprite_at oam_frog + 4 + 0, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

        store_sprite_at oam_frog + 4 + 1, SPR_PATTERN, #0
        store_sprite_at oam_frog + 4 + 1, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

        store_sprite_at oam_frog + 4 + 2, SPR_PATTERN, #1
        store_sprite_at oam_frog + 4 + 2, SPR_ATTRIBUTES, #(AFLAG_FLIP_Y | AFLAG_FLIP_X)

        store_sprite_at oam_frog + 4 + 3, SPR_PATTERN, #0
        store_sprite_at oam_frog + 4 + 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_Y | AFLAG_FLIP_X)
        rts
    :

    lda froggy_state, x
    and #FROGGY_DIRECTION_LEFT
    beq :+
        store_sprite_at oam_frog + 4 + 0, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 4 + 0, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 4 + 1, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 4 + 1, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)

	    store_sprite_at oam_frog + 4 + 2, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 4 + 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 4 + 3, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 4 + 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)
        rts
    :

    lda froggy_state, x
    and #FROGGY_DIRECTION_RIGHT
    beq :+
        store_sprite_at oam_frog + 4 + 0, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 4 + 0, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 4 + 1, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 4 + 1, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

	    store_sprite_at oam_frog + 4 + 2, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 4 + 2, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 4 + 3, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 4 + 3, SPR_ATTRIBUTES, #AFLAG_FLIP_Y
        rts
    :
    rts
.endproc
