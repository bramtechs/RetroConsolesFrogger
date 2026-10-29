.segment "CODE"

OAM_CARS_START = oam + 4

; TODO(bram): actually keep track where we put things on the zeropage
; instead of just picking some offset
STATE_CARS_START = 14

; "struct" Car
; Byte 0: X pos
; Byte 1: Y pos
; Byte 2: Config flags:
;           - bit 0: left 0 / right 1

SIZE_OF_CAR = 3

.macro init_car     index, pos_x, pos_y, config
    lda #pos_x;
    sta STATE_CARS_START + (index * SIZE_OF_CAR) + 0; x
    lda #pos_y;
    sta STATE_CARS_START + (index * SIZE_OF_CAR) + 1; y
    lda #config;
    sta STATE_CARS_START + (index * SIZE_OF_CAR) + 2; config
.endmacro

.proc init_cars
    init_car 0,     60,  16, %00000001
    init_car 1,     100, 32, %00000000
    init_car 2,     20,  64, %00000001

    rts
.endproc

; ========================
; UPDATING CARS
; ========================

; TODO(bram): duplicate code per car because I'm lazy and used a macro
; write a proper loop over all the cars
.macro move_car     car_index, speed    
    lda STATE_CARS_START + (car_index * SIZE_OF_CAR) + 2; config flags

    clc
    lsr; shift right so 0th bit pops off into C

    lda STATE_CARS_START + (car_index * SIZE_OF_CAR) + 0; x
    bcs :+
; move car left
    sbc #speed
    jmp :++
: ; move car right
    adc #speed
    
: ; apply car move
    sta STATE_CARS_START + (car_index * SIZE_OF_CAR) + 0; x
.endmacro

.proc update_cars
    move_car 0, 1
    move_car 1, 2
    move_car 2, 1
    rts
.endproc

; ========================
; DRAWING CARS
; ========================

.macro draw_car_subsprite   sub_index, x_offset, y_offset
    tya
    clc
    adc #y_offset
    sta OAM_CARS_START + ((sub_index) * 4) + 0; y-coord

    lda #$0B
    sta OAM_CARS_START + ((sub_index) * 4) + 1; tile to use
    
    ; Bits 0–1—Indicates which of the four sprite color palette tables to use 
    ; Bit  5—Indicates whether this sprite has priority over the background
    ; Bit  6—Indicates whether to flip the sprite pattern horizontally
    ; Bit  7—Indicates whether to flip the sprite pattern vertically
    lda #%00001100
    sta OAM_CARS_START + ((sub_index) * 4) + 2; attributes as explained above

    txa
    clc
    adc #x_offset
    sta OAM_CARS_START + ((sub_index) * 4) + 3; x-coord
.endmacro

.macro draw_car     car_index
    ldx STATE_CARS_START + (car_index * SIZE_OF_CAR) + 0
    ldy STATE_CARS_START + (car_index * SIZE_OF_CAR) + 1

    draw_car_subsprite (car_index * 4) + 0,   0, 0
    draw_car_subsprite (car_index * 4) + 1,   8, 0
    draw_car_subsprite (car_index * 4) + 2,   0, 8
    draw_car_subsprite (car_index * 4) + 3,   8, 8
.endmacro

.proc draw_cars
    draw_car 0
    draw_car 1
    draw_car 2
    rts
.endproc
