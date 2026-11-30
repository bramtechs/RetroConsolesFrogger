.segment "ZEROPAGE"
box_x:    .res 1
box_y:    .res 1

box2_x:   .res 1
box2_y:   .res 1

square_size: .res 1

; extra rectangle only collision parameters
rect_width:   .res 1
rect_height:  .res 1

rect2_width:  .res 1
rect2_height: .res 1


.segment "CODE"

; AABB routine adapted from "Classic Game Programming On the Nes"
; == Globals ==
; box_x, box_y   - first object top left coords
; box2_x, box2_y - second object top left coords
; square_size          - size for both objects
; == Result ==
; check carry flag
.proc aabb

    ; is object 2 to the right of object 1 + width?
    ; if not early exit
    clc
    lda box_x
    adc square_size
    cmp box2_x
    bcc @exit

    ; is object 2 to the left of object 1?
    ; if not early exit
    clc
    lda box2_x
    adc square_size
    cmp box_x
    bcc @exit

    ; is object 2 below object 1 + height?
    ; if not early exit
    clc
    lda box_y
    adc square_size
    cmp box2_y
    bcc @exit

    ; is object 2 above object 1?
    ; if not early exit
    clc
    lda box2_y
    adc square_size
    cmp box_y
    bcc @exit
    
    ; overlapping!
    sec; set carry
    rts

@exit:
    clc; clear carry
    rts
.endproc



.proc aabb_rect

    lda box_x
    clc
    adc rect_width
    cmp box2_x
    bcc @exit

    lda box2_x
    clc
    adc rect2_width
    cmp box_x
    bcc @exit
     
    lda box_y
    clc
    adc rect_height
    cmp box2_y
    bcc @exit

    lda box2_y
    clc
    adc rect2_height
    cmp box_y
    bcc @exit

    ; ovelap found
    sec
    rts

    @exit:
    ; no collision found
    clc
    rts
.endproc

; box_x, box_y top left of the rectangle
; rect_width, rect_height width and heigth of rect
; box2_x, box2_y coordinates of point
; result in carry flag
.proc point_in_rect
    ; check right edge
    lda box2_x
    cmp box_x
    bcc @exit

    ; check left edge
    lda box_x
    clc
    adc rect_width
    cmp box2_x
    bcc @exit

    ; check top edge

    lda box2_y
    cmp box_y
    bcc @exit

    lda box_y
    clc 
    adc rect_height
    cmp box2_y
    bcc @exit

    ; found collsion
    sec
    rts

    @exit:
    ; no collision found
    clc
    rts
.endproc