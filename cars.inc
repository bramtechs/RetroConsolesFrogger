
OAM_CARS_START = oam + 4

.mac init_car_subsprite x, y
    lda (y)
    sta OAM_CARS_START + 0; y-coord
    lda #$0B
    sta OAM_CARS_START + 1; tile to use

; Bits 0–1—Indicates which of the four sprite color palette tables to use 
; Bit  5—Indicates whether this sprite has priority over the background
; Bit  6—Indicates whether to flip the sprite pattern horizontally
; Bit  7—Indicates whether to flip the sprite pattern vertically
    lda #%00001100
    sta OAM_CARS_START + 2; attributes as explained above

    lda (x)
    sta OAM_CARS_START + 3; x coordinate
.endmac

.mac init_car x,y
    init_car_subsprite (x + 0), (y + 0)
    init_car_subsprite (x + 1), (y + 0)
    init_car_subsprite (x + 0), (y + 1)
    init_car_subsprite (x + 1), (y + 1)
.endmac

.proc init_cars
    init_car 10, 10
    init_car 9, 11
    init_car 8, 12
    rts
.endproc

.proc move_cars

.endproc