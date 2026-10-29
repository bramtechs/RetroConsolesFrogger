.segment "CODE"

.proc poll_inputs
    lda #1
    sta JOYPAD1 ; let the controller write to latch 
    lda #0
    sta JOYPAD1 ; turn latch back off se we can read a single snapshot of buttons presses

    ldx #8 ; 8 diffrent buttons
    button_loop:
        ; by loading the value from the JOYPAD we only load 1 button at a time 
        ; (the button is stored in bit 0)
        lda JOYPAD1 
        lsr A ; shift bit 0 from the accumulator into the carry flag

        ; store the button press by "pushing it" from the right 
        ; so after 8 rotates all butons will be at their correct position
        ror gamepad_buttons

        dex 
        bne button_loop ; if x is not 0 read next button
    rts 
.endproc