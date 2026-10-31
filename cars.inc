.segment "CODE"

OAM_CARS_START = oam + 4

; TODO(bram): actually keep track where we put things on the zeropage
; instead of just picking some offset
STATE_CARS_START = 14

; "struct" Car
; Byte 0: X pos
; Byte 1: Y pos
; Byte 2: speed
; Byte 3: Config flags:
;           - bit 0: left 0 / right 1

SIZE_OF_CAR = 4
NUMBER_OF_CARS = 4

.macro init_car     index, pos_x, pos_y, speed, config
    lda #pos_x;
    sta STATE_CARS_START + (index * SIZE_OF_CAR) + 0; x
    lda #pos_y;
    sta STATE_CARS_START + (index * SIZE_OF_CAR) + 1; y
    lda #speed;
    sta STATE_CARS_START + (index * SIZE_OF_CAR) + 2; speed
    lda #config;
    sta STATE_CARS_START + (index * SIZE_OF_CAR) + 3; config
.endmacro

.proc init_cars
    init_car 0,     60,  16, 1, %00000001
    init_car 1,     100, 32, 2, %00000000
    init_car 2,     20,  64, 1, %00000001
    init_car 3,     5,   90, 4, %00000001

    rts
.endproc

; ========================
; UPDATING CARS
; ========================

.proc update_cars
    ldx #STATE_CARS_START; X is start of next car "struct"
    ldy #0; car counter

update_car:
    lda 3, X; config flags

    clc
    lsr; shift right so 0th bit pops off into C

    lda 0, X; x position
    bcs :+
; move car left
    clc
    sbc 2, X
    jmp :++
: ; move car right
    clc
    adc 2, X
: ; apply car move in x dir
    sta 0, X;

    txa
    clc
    adc #SIZE_OF_CAR
    tax
    iny

    cpy #NUMBER_OF_CARS
    bcc update_car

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
    draw_car 3
    rts
.endproc
