.segment "ZEROPAGE"
froggy_x_pos: 		.res 1 ; x pos of the player
froggy_y_pos: 		.res 1 ; y pos of the player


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


.proc update_froggy_position
    update_direction_negative PAD_UP, froggy_y_pos, UP       ; update the y position
    update_direction_positive PAD_DOWN, froggy_y_pos, DOWN   ; update the y position
    update_direction_negative PAD_LEFT, froggy_x_pos, LEFT   ; update the x position
    update_direction_positive PAD_RIGHT, froggy_x_pos, RIGHT ; update the x position
    rts
.endproc