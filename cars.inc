
OAM_CARS_START = oam + 4

.macro init_car_subsprite offset, pos_x, pos_y
    lda #pos_y
    sta OAM_CARS_START + (offset * 4) + 0; y-coord
    lda #$0B
    sta OAM_CARS_START + (offset * 4) + 1; tile to use

; Bits 0–1—Indicates which of the four sprite color palette tables to use 
; Bit  5—Indicates whether this sprite has priority over the background
; Bit  6—Indicates whether to flip the sprite pattern horizontally
; Bit  7—Indicates whether to flip the sprite pattern vertically
    lda #%00001100
    sta OAM_CARS_START + (offset * 4) + 2; attributes as explained above

    lda #pos_x
    sta OAM_CARS_START + (offset * 4) + 3; x coordinate
.endmacro

.macro init_car index, car_x, car_y
    init_car_subsprite 0, (car_x + 0), (car_y + 0)
    init_car_subsprite 1, (car_x + 8), (car_y + 0)
    init_car_subsprite 2, (car_x + 0), (car_y + 8)
    init_car_subsprite 3, (car_x + 8), (car_y + 8)
.endmacro

.proc init_cars
    init_car 0, 10, 10
    init_car 1, 9, 11
    init_car 2, 8, 12
    rts
.endproc

.proc move_cars

.endproc