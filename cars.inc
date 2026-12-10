NUMBER_OF_CARS = 12
SIZE_OF_CAR = 4
SPRITES_PER_CAR = 2
CAR_OAM_SIZE = SPRITES_PER_CAR * SIZE_OF_SPRITE

CAR_LEFT_OFFSET = 0 * SIZE_OF_SPRITE
CAR_RIGHT_OFFSET = 1 * SIZE_OF_SPRITE

CAR_PALETTE_INDEX = 2
CHAR_CAR_FRONT = $0D
CHAR_CAR_BACK = $0F

CHAR_MOWER_FRONT = $1B
CHAR_MOWER_BACK = $1D

FLAG_IS_MOWER = %00000010

.segment "ZEROPAGE"
start_car_draw_offset: .res 1

.segment "BSS"
cars_x_pos: .res NUMBER_OF_CARS
cars_y_pos: .res NUMBER_OF_CARS
cars_speed: .res NUMBER_OF_CARS
; bit 0: left 0 / right 1
cars_config_flags: .res NUMBER_OF_CARS

.segment "OAM"
oam_cars: .res CAR_OAM_SIZE * NUMBER_OF_CARS

.segment "CODE"

.macro init_car     index, pos_x, pos_y, speed, config
    ldx #index
    lda #pos_x;
    sta cars_x_pos, X
    lda #pos_y;
    sta cars_y_pos, X
    lda #speed;
    sta cars_speed, X
    lda #config;
    sta cars_config_flags, X
.endmacro

.proc init_cars
    init_car 0,     60,  (16*8), 1, %00000001
    init_car 1,     200,  (28*8), 1, %00000010
    init_car 2,     120,  (16*8), 1, %00000001
    init_car 3,     160,  (18*8), 1, %00000000
    init_car 4,     100, (18*8), 1, %00000000
    init_car 5,     80,  (20*8), 1, %00000001
    init_car 6,     5,   (20*8), 1, %00000001
    init_car 7,     80,   (22*8), 1, %00000000
    init_car 8,     140,   (22*8), 1, %0000000
    init_car 9,     200, (24*8), 1, %00000001
    init_car 10,     160, (24*8), 1, %00000001
    init_car 11,     200,  (12*8), 1, %00000010

    rts
.endproc

; ========================
; UPDATING CARS
; ========================

.proc update_cars
    ldx #0;

update_car:
; ===================
; car movement
; ===================
    lda cars_config_flags, X

    clc
    lsr; shift right so 0th bit pops off into C

    lda cars_x_pos, X;
    bcs @move_right
@move_left:
    sec; not clc or will move twice as fast!
    sbc cars_speed, X
    jmp @apply_move

@move_right:
    clc
    adc cars_speed, X
    
@apply_move:
    sta cars_x_pos, X;

; ===================
; car collisions
; ===================
    
    ; save x index as check_froggy_collisions uses it
    txa
    pha

    lda cars_y_pos, X; store car Y
    tay
    lda cars_x_pos, X; store car X
    tax
    jsr check_froggy_collisions
    
    ; restore indices
    pla
    tax

; ===================
; done with this car,

; advance to next car
    inx
    cpx #NUMBER_OF_CARS
    bcc update_car

    rts
.endproc

.proc increment_car_speed
    ;todo document
    lda current_level
    and #%00000011
    cmp #0
    beq @speed_up_uneven_cars

    and #%00000011
    cmp #2
    beq @speed_up_even_cars

    jmp @skip_speedup

    @speed_up_even_cars:
        ldx #0
        jmp @car_loop
    @speed_up_uneven_cars:
        ldx #2


    @car_loop:
        ; incerement by 2 to only update even or uneven 

        inc cars_speed, x 
        inx
        inc cars_speed, x 
        inx
        inx
        inx

        cpx #NUMBER_OF_CARS
        bcc @car_loop

    @skip_speedup:
    rts
.endproc

; set X and Y registers to car position
.proc check_froggy_collisions
    stx box_x
    sty box_y

    lda #FROGGY_HITBOX_SIZE
    sta square_size

    ldx #0

@check_froggy:
    lda froggy_x_pos, x
    sta next_splat_x
    clc
    adc #FROGGY_HITBOX_PADDING 
    sta box2_x

    lda froggy_y_pos, x
    sta next_splat_y
    clc
    adc #FROGGY_HITBOX_PADDING 
    sta box2_y

    jsr aabb
    bcc @skip_froggy_hit
    
    stx next_splat_frog_index
    jsr place_splat

    jsr play_squash_sfx
    jsr hurt_froggy; will use X as frog index

@skip_froggy_hit:
    inx
    cpx players_amount
    bcc @check_froggy

    rts
.endproc

; ========================
; DRAWING CARS
; ========================

; X register is index of the car to draw
; Y oam offset to draw at
.proc draw_car
    ; Update positions
    lda cars_y_pos, X; y-coord
    sta oam_cars + CAR_LEFT_OFFSET + SPR_Y, Y
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_Y, Y
    
    lda cars_x_pos, X; x-coord
    sta oam_cars + CAR_LEFT_OFFSET + SPR_X, Y
    clc
    adc #8 ; offset by 1 tile
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_X, Y

    lda cars_config_flags, X
    and #FLAG_IS_MOWER
    bne @draw_mower

    lda cars_config_flags, X

    clc
    lsr; shift right so 0th bit pops off into C

    bcs @draw_facing_right
@draw_facing_left:
    ; Left sprite
    lda #CHAR_CAR_FRONT
    sta oam_cars + CAR_LEFT_OFFSET + SPR_INDEX, Y
    lda #CAR_PALETTE_INDEX
    sta oam_cars + CAR_LEFT_OFFSET + SPR_ATTRIBUTES, Y

    ; Right sprite
    lda #CHAR_CAR_BACK
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_INDEX, Y
    lda #CAR_PALETTE_INDEX
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_ATTRIBUTES, Y

    jmp @after_drawing
@draw_facing_right:
    ; Left sprite
    lda #CHAR_CAR_BACK
    sta oam_cars + CAR_LEFT_OFFSET + SPR_INDEX, Y
    lda #AFLAG_FLIP_X | CAR_PALETTE_INDEX
    sta oam_cars + CAR_LEFT_OFFSET + SPR_ATTRIBUTES, Y

    ; Right sprite
    lda #CHAR_CAR_FRONT
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_INDEX, Y
    lda #AFLAG_FLIP_X | CAR_PALETTE_INDEX
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_ATTRIBUTES, Y
    jmp @after_drawing
@draw_mower:
    lda #CHAR_MOWER_FRONT
    sta oam_cars + CAR_LEFT_OFFSET + SPR_INDEX, Y
    lda #CAR_PALETTE_INDEX
    sta oam_cars + CAR_LEFT_OFFSET + SPR_ATTRIBUTES, Y

    lda #CHAR_MOWER_BACK
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_INDEX, Y
    lda #CAR_PALETTE_INDEX
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_ATTRIBUTES, Y
@after_drawing:
    rts
.endproc

.proc draw_cars
    ldx start_car_draw_offset ; car index
    ldy #0

@draw_car:
    jsr draw_car

    inx

    ; overflow
    cpx #NUMBER_OF_CARS
    bne @skip
    ldx #0
@skip:

    tya
    clc
    adc #CAR_OAM_SIZE
    tay

    cpx start_car_draw_offset
    bne @draw_car

    inc start_car_draw_offset
    
    ; overflow
    lda start_car_draw_offset
    cmp #NUMBER_OF_CARS
    bne @skip2
    lda #0
    sta start_car_draw_offset
@skip2:

    rts
.endproc