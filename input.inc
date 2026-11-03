; Joystick/Controller values
JOYPAD1 = $4016 ; Joypad 1 (Read/Write)

; Gamepad bit values
PAD_A      = %00000001
PAD_B      = %00000010
PAD_SELECT = %00000100
PAD_START  = %00001000
PAD_UP      = %00010000
PAD_DOWN      = %00100000
PAD_LEFT      = %01000000
PAD_RIGHT      = %10000000

DPAD_MASK = PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT


.segment "CODE"

.proc poll_inputs
    ; first save the current input to the previous input
    lda buttons_held
    sta buttons_held_prev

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
        ror buttons_held

        dex 
        bne button_loop ; if x register is not 0 read next button

    
    lda buttons_held_prev ; get the previously held buttons
    eor #$FF ; flip al bits of the previously held buttons (neccesary for next instruction)
    and buttons_held ; if NOT previously held AND currently held THEN button was pressed this frame
    sta buttons_pressed ; keep the just pressed value in buttons_pressed variable

    rts 
.endproc