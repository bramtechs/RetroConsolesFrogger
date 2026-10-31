.segment "ZEROPAGE"
froggy_x_pos: 		.res 1 ; x pos of the player
froggy_y_pos: 		.res 1 ; y pos of the player

.segment "OAM"
oam_frog: .res (4 * 4)

.segment "CODE"

.macro update_direction_positive      button, position, direction
    lda buttons_pressed ; get the buttons pressed THIS frame
    and #button; check if button bit is turned on
    beq :+ ; skip  movement change if buttons is not pressed 
        lda position ; get the previous pos
        clc                 
        adc #16 ; move by 16 pixels since the player is a 2x2 sprite
        sta position ; save the new position
        froggy_look direction
    :
.endmacro

.macro update_direction_negative      button, position, direction
    lda buttons_pressed ; get the buttons pressed THIS frame
    and #button ; check if button bit is turned on
    beq :+ ; skip  movement change if buttons is not pressed 
        lda position ; get the previous pos
        sec
        sbc #16 ; move by 16 pixels since the player is a 2x2 sprite
        sta position ; save the new position
        froggy_look direction
    :
.endmacro


.mac froggy_look direction
    ; 0 = TOP_LEFT, 2 = TOP_RIGHT
    ; 1 = BOTTOM_LEFT, 3 = BOTTOM_RIGHT

    .if .xmatch(direction, LEFT)
        ; TODO
	    store_sprite_at oam_frog + 0, SPR_PATTERN, #2
	    store_sprite_at oam_frog +0, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 1, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)

	    store_sprite_at oam_frog + 2, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 3, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)
    .elseif .xmatch(direction, RIGHT)
	    store_sprite_at oam_frog + 0, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 0, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 1, SPR_PATTERN, #3
	    store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

	    store_sprite_at oam_frog + 2, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 3, SPR_PATTERN, #2
	    store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #AFLAG_FLIP_Y
    .elseif .xmatch(direction, DOWN)
	    store_sprite_at oam_frog + 0, SPR_PATTERN, #1
	    store_sprite_at oam_frog + 0, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

	    store_sprite_at oam_frog + 1, SPR_PATTERN, #0
	    store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

	    store_sprite_at oam_frog + 2, SPR_PATTERN, #1
	    store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #(AFLAG_FLIP_Y | AFLAG_FLIP_X)

	    store_sprite_at oam_frog + 3, SPR_PATTERN, #0
	    store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_Y | AFLAG_FLIP_X)
    .elseif .xmatch(direction, UP)
	    store_sprite_at oam_frog + 0, SPR_PATTERN, #0
	    store_sprite_at oam_frog + 0, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 1, SPR_PATTERN, #1
	    store_sprite_at oam_frog + 1, SPR_ATTRIBUTES, #0

	    store_sprite_at oam_frog + 2, SPR_PATTERN, #0
	    store_sprite_at oam_frog + 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite_at oam_frog + 3, SPR_PATTERN, #1
	    store_sprite_at oam_frog + 3, SPR_ATTRIBUTES, #AFLAG_FLIP_X
	.else
		.assert 0, warning, "Invalid direction given"
    .endif
.endmac


.proc update_froggy_position
    update_direction_negative PAD_UP, froggy_y_pos, UP       ; update the y position
    update_direction_positive PAD_DOWN, froggy_y_pos, DOWN   ; update the y position
    update_direction_negative PAD_LEFT, froggy_x_pos, LEFT   ; update the x position
    update_direction_positive PAD_RIGHT, froggy_x_pos, RIGHT ; update the x position
    rts
.endproc


.proc draw_froggy
    ; 0 = TOP_LEFT, 2 = TOP_RIGHT
    ; 1 = BOTTOM_LEFT, 3 = BOTTOM_RIGHT

    lda froggy_x_pos
    store_sprite_at oam_frog +0, SPR_X
    store_sprite_at oam_frog +1, SPR_X
    clc
    adc #8
    store_sprite_at oam_frog +2, SPR_X
    store_sprite_at oam_frog +3, SPR_X

    lda froggy_y_pos
    store_sprite_at oam_frog + 0, SPR_Y
    store_sprite_at oam_frog + 2, SPR_Y
    clc
    adc #8
    store_sprite_at oam_frog + 1, SPR_Y
    store_sprite_at oam_frog + 3, SPR_Y

    rts
.endproc


.proc init_froggy
    lda #112 ; x starting pos frog
    sta froggy_x_pos
    lda #208 ; y starting pos frog
    sta froggy_y_pos
    froggy_look UP ; let the frog face up at the start
    jsr draw_froggy ; apply our changes by writing to the oam
    rts
.endproc
