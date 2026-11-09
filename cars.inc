; "struct" Car
; Byte 0: X pos
; Byte 1: Y pos
; Byte 2: speed
; Byte 3: Config flags:
;         - bit 0: left 0 / right 1

SIZE_OF_CAR = 4
SIZE_OF_SPRITE = 4
NUMBER_OF_CARS = 5

.segment "ZEROPAGE"
cars_state: .res SIZE_OF_CAR * NUMBER_OF_CARS

.segment "OAM"
oam_cars: .res NUMBER_OF_CARS * 4 * SIZE_OF_SPRITE

.segment "CODE"

.macro init_car     index, pos_x, pos_y, speed, config
    lda #pos_x;
    sta cars_state + (index * SIZE_OF_CAR) + 0; x
    lda #pos_y;
    sta cars_state + (index * SIZE_OF_CAR) + 1; y
    lda #speed;
    sta cars_state + (index * SIZE_OF_CAR) + 2; speed
    lda #config;
    sta cars_state + (index * SIZE_OF_CAR) + 3; config
.endmacro

.proc init_cars
    init_car 0,     60,  (16*8), 1, %00000001
    init_car 1,     100, (18*8), 1, %00000000
    init_car 2,     20,  (20*8), 1, %00000001
    init_car 3,     5,   (22*8), 1, %00000001
    init_car 4,     200, (24*8), 1, %00000000

    rts
.endproc

; ========================
; UPDATING CARS
; ========================

.proc update_cars
    ldx #cars_state; X is start of next car "struct"
    ldy #0; car counter

update_car:
; ===================
; car movement
; ===================
    lda 3, X; config flags

    clc
    lsr; shift right so 0th bit pops off into C

    lda 0, X; x position
    bcs @move_right
@move_left:
    sec; not clc or will move twice as fast!
    sbc 2, X
    jmp @apply_move

@move_right:
    clc
    adc 2, X
    
@apply_move:
    sta 0, X;

; ===================
; car collisions
; ===================
    
    ; save indices as check_froggy_collisions uses it
    txa
    pha
    tya
    pha

    lda 1, X; store car Y
    tay
    lda 0, X; store car X
    tax
    jsr check_froggy_collisions
    
    ; restore indices
    pla
    tay
    pla
    tax

; ===================
; done with this car,

; advance to next car
    txa
    clc
    adc #SIZE_OF_CAR
    tax

    iny
    cpy #NUMBER_OF_CARS
    bcc update_car

    rts
.endproc

; set X and Y registers to car position
.proc check_froggy_collisions
    FROGGY_PADDING = 2
    FROGGY_SIZE = 16 - (FROGGY_PADDING * 2)

    stx square_x
    sty square_y

    lda #FROGGY_SIZE
    sta square_size

    ldx #0

@check_froggy:
    lda froggy_x_pos, x
    clc
    adc #FROGGY_PADDING
    sta square2_x

    lda froggy_y_pos, x
    clc
    adc #FROGGY_PADDING
    sta square2_y

    jsr aabb
    bcc @skip_froggy_hit

    jsr respawn_froggy; will use X as frog index

@skip_froggy_hit:
    inx
    cpx players_amount
    bcc @check_froggy

    rts
.endproc

; ========================
; DRAWING CARS
; ========================

.proc draw_cars
    ldx #cars_state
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
    sta oam_cars + (SIZE_OF_SPRITE * 0) + 0, Y

    lda #$04; tile to use
    sta oam_cars + (SIZE_OF_SPRITE * 0) + 1, Y

    lda #%00001100; attributes
    sta oam_cars + (SIZE_OF_SPRITE * 0) + 2, Y

    lda 0, X; x-coord
    sta oam_cars + (SIZE_OF_SPRITE * 0) + 3, Y
; ------------

; --- TR -----
    lda 1, X; y-coord
    sta oam_cars + (SIZE_OF_SPRITE * 1) + 0, Y

    lda #$05; tile to use
    sta oam_cars + (SIZE_OF_SPRITE * 1) + 1, Y

    lda #%00001100; attributes
    sta oam_cars + (SIZE_OF_SPRITE * 1) + 2, Y

    lda 0, X; x-coord
    clc
    adc #8
    sta oam_cars + (SIZE_OF_SPRITE * 1) + 3, Y
; ------------

; --- BL -----
    lda 1, X; y-coord
    clc
    adc #8
    sta oam_cars + (SIZE_OF_SPRITE * 2) + 0, Y

    lda #$06; tile to use
    sta oam_cars + (SIZE_OF_SPRITE * 2) + 1, Y

    lda #%00001100; attributes
    sta oam_cars + (SIZE_OF_SPRITE * 2) + 2, Y

    lda 0, X; x-coord
    sta oam_cars + (SIZE_OF_SPRITE * 2) + 3, Y
; ------------

; --- BR -----
    lda 1, X; y-coord
    clc
    adc #8
    sta oam_cars + (SIZE_OF_SPRITE * 3) + 0, Y

    lda #$07; tile to use
    sta oam_cars + (SIZE_OF_SPRITE * 3) + 1, Y

    lda #%00001100; attributes
    sta oam_cars + (SIZE_OF_SPRITE * 3) + 2, Y

    lda 0, X; x-coord
    clc
    adc #8
    sta oam_cars + (SIZE_OF_SPRITE * 3) + 3, Y
; ------------

    rts
.endproc

.proc _draw_car_facing_right
; --- TL -----
    lda 1, X; y-coord
    sta oam_cars + (SIZE_OF_SPRITE * 0) + 0, Y

    lda #$05; tile to use
    sta oam_cars + (SIZE_OF_SPRITE * 0) + 1, Y

    lda #%01001100; attributes
    sta oam_cars + (SIZE_OF_SPRITE * 0) + 2, Y

    lda 0, X; x-coord
    sta oam_cars + (SIZE_OF_SPRITE * 0) + 3, Y
; ------------

; --- TR -----
    lda 1, X; y-coord
    sta oam_cars + (SIZE_OF_SPRITE * 1) + 0, Y

    lda #$04; tile to use
    sta oam_cars + (SIZE_OF_SPRITE * 1) + 1, Y

    lda #%01001100; attributes
    sta oam_cars + (SIZE_OF_SPRITE * 1) + 2, Y

    lda 0, X; x-coord
    clc
    adc #8
    sta oam_cars + (SIZE_OF_SPRITE * 1) + 3, Y
; ------------

; --- BL -----
    lda 1, X; y-coord
    clc
    adc #8
    sta oam_cars + (SIZE_OF_SPRITE * 2) + 0, Y

    lda #$07; tile to use
    sta oam_cars + (SIZE_OF_SPRITE * 2) + 1, Y

    lda #%01001100; attributes
    sta oam_cars + (SIZE_OF_SPRITE * 2) + 2, Y

    lda 0, X; x-coord
    sta oam_cars + (SIZE_OF_SPRITE * 2) + 3, Y
; ------------

; --- BR -----
    lda 1, X; y-coord
    clc
    adc #8
    sta oam_cars + (SIZE_OF_SPRITE * 3) + 0, Y

    lda #$06; tile to use
    sta oam_cars + (SIZE_OF_SPRITE * 3) + 1, Y

    lda #%01001100; attributes
    sta oam_cars + (SIZE_OF_SPRITE * 3) + 2, Y

    lda 0, X; x-coord
    clc
    adc #8
    sta oam_cars + (SIZE_OF_SPRITE * 3) + 3, Y
; ------------

    rts
.endproc