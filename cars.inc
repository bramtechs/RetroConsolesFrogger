.segment "CODE"

OAM_CARS_START = oam + 16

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
SIZE_OF_SPRITE = 4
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
    init_car 3,     5,   80, 4, %00000001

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
    bcs @move_right
@move_left:
    clc
    sbc 2, X
    jmp @apply_move

@move_right:
    clc
    adc 2, X
    
@apply_move:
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

.proc draw_cars
    ldx #STATE_CARS_START
    ldy #0

@draw_car:
    lda 3, X; config flags

    clc
    lsr; shift right so 0th bit pops off into C

    bcs @draw_facing_right
@draw_facing_left:
    jsr _draw_car_facing_left
    jmp @after_drawing

@draw_facing_right:
    jsr _draw_car_facing_right

@after_drawing:
    txa
    clc
    adc #SIZE_OF_CAR
    tax

    tya
    clc
    adc #(SIZE_OF_SPRITE * 4)
    cmp #(NUMBER_OF_CARS * SIZE_OF_SPRITE * 4)
    tay
    bcc @draw_car

    rts
.endproc

.proc _draw_car_facing_left
; --- TL -----
    lda 1, X; y-coord
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 0) + 0, Y

    lda #$04; tile to use
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 0) + 1, Y

    lda #%00001100; attributes
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 0) + 2, Y

    lda 0, X; x-coord
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 0) + 3, Y
; ------------

; --- TR -----
    lda 1, X; y-coord
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 1) + 0, Y

    lda #$05; tile to use
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 1) + 1, Y

    lda #%00001100; attributes
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 1) + 2, Y

    lda 0, X; x-coord
    clc
    adc #8
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 1) + 3, Y
; ------------

; --- BL -----
    lda 1, X; y-coord
    clc
    adc #8
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 2) + 0, Y

    lda #$06; tile to use
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 2) + 1, Y

    lda #%00001100; attributes
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 2) + 2, Y

    lda 0, X; x-coord
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 2) + 3, Y
; ------------

; --- BR -----
    lda 1, X; y-coord
    clc
    adc #8
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 3) + 0, Y

    lda #$07; tile to use
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 3) + 1, Y

    lda #%00001100; attributes
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 3) + 2, Y

    lda 0, X; x-coord
    clc
    adc #8
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 3) + 3, Y
; ------------

    rts
.endproc

.proc _draw_car_facing_right
; --- TL -----
    lda 1, X; y-coord
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 0) + 0, Y

    lda #$05; tile to use
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 0) + 1, Y

    lda #%01001100; attributes
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 0) + 2, Y

    lda 0, X; x-coord
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 0) + 3, Y
; ------------

; --- TR -----
    lda 1, X; y-coord
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 1) + 0, Y

    lda #$04; tile to use
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 1) + 1, Y

    lda #%01001100; attributes
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 1) + 2, Y

    lda 0, X; x-coord
    clc
    adc #8
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 1) + 3, Y
; ------------

; --- BL -----
    lda 1, X; y-coord
    clc
    adc #8
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 2) + 0, Y

    lda #$07; tile to use
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 2) + 1, Y

    lda #%01001100; attributes
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 2) + 2, Y

    lda 0, X; x-coord
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 2) + 3, Y
; ------------

; --- BR -----
    lda 1, X; y-coord
    clc
    adc #8
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 3) + 0, Y

    lda #$06; tile to use
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 3) + 1, Y

    lda #%01001100; attributes
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 3) + 2, Y

    lda 0, X; x-coord
    clc
    adc #8
    sta OAM_CARS_START + (SIZE_OF_SPRITE * 3) + 3, Y
; ------------

    rts
.endproc