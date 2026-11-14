.segment "ZEROPAGE"
square_x:    .res 1
square_y:    .res 1

square2_x:   .res 1
square2_y:   .res 1

square_size: .res 1

.segment "CODE"

; AABB routine adapted from "Classic Game Programming On the Nes"
; == Globals ==
; square_x, square_y   - first object top left coords
; square2_x, square2_y - second object top left coords
; square_size          - size for both objects
; == Result ==
; check carry flag
.proc aabb

    ; is object 2 to the right of object 1 + width?
    ; if not early exit
    clc
    lda square_x
    adc square_size
    cmp square2_x
    bcc @exit

    ; is object 2 to the left of object 1?
    ; if not early exit
    clc
    lda square2_x
    adc square_size
    cmp square_x
    bcc @exit

    ; is object 2 below object 1 + height?
    ; if not early exit
    clc
    lda square_y
    adc square_size
    cmp square2_y
    bcc @exit

    ; is object 2 above object 1?
    ; if not early exit
    clc
    lda square2_y
    adc square_size
    cmp square_y
    bcc @exit
    
    ; overlapping!
    sec; set carry
    rts

@exit:
    clc; clear carry
    rts
.endproc
