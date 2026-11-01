FROGGY_SPEED = 2 ; speed of the frog in pixels per frame (best divisible by 16)

FROGGY_IS_MOVING     = %00000001 ; the is moving status bit

; the direction bits of the direction froggy is facing stored in froggy_state
FROGGY_DIRECTION_UP    = %00000010 
FROGGY_DIRECTION_DOWN  = %00000100 
FROGGY_DIRECTION_LEFT  = %00001000 
FROGGY_DIRECTION_RIGHT = %00010000 

; used to turn all directions off 
FROGGY_DIRECTION_ALL = FROGGY_DIRECTION_UP | FROGGY_DIRECTION_DOWN | FROGGY_DIRECTION_LEFT | FROGGY_DIRECTION_RIGHT



.segment "ZEROPAGE"
froggy_x_pos:           .res 1 ; x pos of froggy
froggy_y_pos: 	        .res 1 ; y pos of froggy
froggy_moved_this_jump: .res 1 ; the amount of pixels the frog moved since the start of the jump



froggy_state:           .res 1 ; bit 0   : is moving
                               ; bit 1-4 : direction moving 
                               ; bit 5-7 : unused for now

.segment "OAM"
oam_frog: .res (4 * 4)

.segment "CODE"

.proc froggy_look
    ; 0 = TOP_LEFT, 2 = TOP_RIGHT
    ; 1 = BOTTOM_LEFT, 3 = BOTTOM_RIGHT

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
        rts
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
        rts
    :

    lda froggy_state
    and #FROGGY_DIRECTION_LEFT
    beq :+
        store_sprite_at oam_frog + 0, SPR_PATTERN, #2
	    store_sprite_at oam_frog +0, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 1, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)

	    store_sprite_at oam_frog + 2, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 3, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)
        rts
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
        rts
    :
.endproc

.macro handle_button_input      button, position_axis_var, amount, direction
    lda buttons_pressed ; get the buttons pressed THIS frame
    and #button; check if button bit is turned on
    beq :+ ; skip  movement change if buttons is not pressed 

        ;lda position_axis_var ; get the previous pos
        ;clc
        ;adc #<amount ; move by 16 pixels since the player is a 2x2 sprite
        ;sta position_axis_var ; save the new position

        lda froggy_state
        ora #FROGGY_IS_MOVING ; toggle the is moving bit on
        and #<~FROGGY_DIRECTION_ALL ; turn previous direction bits off (<~ means flipping all bits at assembly time)
        ora #direction ; toggle the corresponding direction bit on
        sta froggy_state

        lda #0
        sta froggy_moved_this_jump ; reset distance of last jump
    :
.endmacro

.proc init_froggy
    lda #112 ; x starting pos frog
    sta froggy_x_pos
    lda #208 ; y starting pos frog
    sta froggy_y_pos

    
    ; set the starting direction of the frog 
    lda #FROGGY_DIRECTION_UP
    sta froggy_state
    
    
    jsr draw_froggy ; apply our changes by writing to the oam
    rts
.endproc

.proc update_froggy
    lda froggy_state
    and #FROGGY_IS_MOVING
    bne :+                  ; already moving, ignore buttons
        jsr check_buttons_inputs
    :
    jsr update_position
    rts
.endproc

.proc check_buttons_inputs
    ; check for button inputs and modify the froggy state if one was pressed
    handle_button_input PAD_UP,    froggy_y_pos, -16, FROGGY_DIRECTION_UP
    handle_button_input PAD_DOWN,  froggy_y_pos,  16, FROGGY_DIRECTION_DOWN
    handle_button_input PAD_LEFT,  froggy_x_pos, -16, FROGGY_DIRECTION_LEFT
    handle_button_input PAD_RIGHT, froggy_x_pos,  16, FROGGY_DIRECTION_RIGHT
    rts
.endproc

.proc update_position ; TODO: clean this up too much repeating code
    lda froggy_state ; get the frog state
    and #FROGGY_IS_MOVING
    beq skip_movement_update ; froggy is not moving

    lda froggy_state ; get the frog state
    and #FROGGY_DIRECTION_UP
    beq :+
        lda froggy_y_pos ; get the previous pos
        sec
        sbc #FROGGY_SPEED
        sta froggy_y_pos; save the new position

        lda froggy_moved_this_jump
        clc 
        adc #FROGGY_SPEED
        sta froggy_moved_this_jump
        cmp #16
        bcc :+
            lda froggy_state
            and #<~FROGGY_IS_MOVING ; <~ means flip all bits at assembly time
            sta froggy_state
    :
    
    lda froggy_state ; get the frog state
    and #FROGGY_DIRECTION_DOWN
    beq :+
        lda froggy_y_pos ; get the previous pos
        clc
        adc #FROGGY_SPEED
        sta froggy_y_pos; save the new position

        
        lda froggy_moved_this_jump
        clc 
        adc #FROGGY_SPEED
        sta froggy_moved_this_jump
        cmp #16
        bcc :+
            lda froggy_state
            and #<~FROGGY_IS_MOVING
            sta froggy_state
    :
    
    lda froggy_state ; get the frog state
    and #FROGGY_DIRECTION_LEFT
    beq :+
        lda froggy_x_pos; get the previous pos
        sec
        sbc #FROGGY_SPEED
        sta froggy_x_pos; save the new position

        
        lda froggy_moved_this_jump
        clc 
        adc #FROGGY_SPEED
        sta froggy_moved_this_jump
        cmp #16
        bcc :+
            lda froggy_state
            and #<~FROGGY_IS_MOVING
            sta froggy_state    
    :
    
    lda froggy_state ; get the frog state
    and #FROGGY_DIRECTION_RIGHT
    beq :+
        lda froggy_x_pos; get the previous pos
        clc
        adc #FROGGY_SPEED
        sta froggy_x_pos; save the new position

        
        lda froggy_moved_this_jump
        clc 
        adc #FROGGY_SPEED
        sta froggy_moved_this_jump
        cmp #16
        bcc :+
            lda froggy_state
            and #<~FROGGY_IS_MOVING
            sta froggy_state    
    :

    skip_movement_update:
    rts
.endproc

.proc draw_froggy
    jsr froggy_look ; let the sprites face in the correct diretion based on froggy_state flags

    ; 0 = TOP_LEFT, 2 = TOP_RIGHT
    ; 1 = BOTTOM_LEFT, 3 = BOTTOM_RIGHT
    ; store the the position values to the OAM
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

    rts
.endproc
