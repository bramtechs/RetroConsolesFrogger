.include "spritedefs.inc"

NUMBER_OF_CARS = 9
SIZE_OF_CAR = 4
SPRITES_PER_CAR = 2
CAR_OAM_SIZE = SPRITES_PER_CAR * SIZE_OF_SPRITE

CAR_LEFT_OFFSET = 0 * SIZE_OF_SPRITE
CAR_RIGHT_OFFSET = 1 * SIZE_OF_SPRITE

CAR_PALETTE_INDEX = 2
CHAR_CAR_FRONT = $0D
CHAR_CAR_BACK = $0F

.segment "ZEROPAGE"
car_draw_start_index: .res 1

.segment "BSS"
cars_x_pos: .res NUMBER_OF_CARS
cars_y_pos: .res NUMBER_OF_CARS
cars_speed: .res NUMBER_OF_CARS
; bit 0: left 0 / right 1
cars_config_flags: .res NUMBER_OF_CARS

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
    init_car 1,     120,  (16*8), 1, %00000001
    init_car 2,     160,  (16*8), 1, %00000001
    init_car 3,     180,  (16*8), 1, %00000001
    init_car 4,     220,  (16*8), 1, %00000001
    init_car 5,     100, (18*8), 1, %00000000
    init_car 6,     20,  (20*8), 1, %00000001
    init_car 7,     5,   (22*8), 1, %00000001
    init_car 8,     200, (24*8), 1, %00000000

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

; set X and Y registers to car position
.proc check_froggy_collisions
    stx box_x
    sty box_y

    lda #FROGGY_HITBOX_SIZE
    sta square_size

    ldx #0

@check_froggy:
    lda froggy_x_pos, x
    clc
    adc #FROGGY_HITBOX_PADDING 
    sta box2_x

    lda froggy_y_pos, x
    clc
    adc #FROGGY_HITBOX_PADDING 
    sta box2_y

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

; X register is index of the car to draw
.proc draw_car
    ldy next_oam_sprite

    ; Update positions
    lda cars_y_pos, X; y-coord
    sta oam + CAR_LEFT_OFFSET + SPR_Y, Y
    sta oam + CAR_RIGHT_OFFSET + SPR_Y, Y

    lda cars_x_pos, X; x-coord
    sta oam + CAR_LEFT_OFFSET + SPR_X, Y
    clc
    adc #8 ; offset by 1 tile
    sta oam + CAR_RIGHT_OFFSET + SPR_X, Y

    lda cars_config_flags, X

    clc
    lsr; shift right so 0th bit pops off into C

    bcs @draw_facing_right
@draw_facing_left:
    ; Left sprite
    lda #CHAR_CAR_FRONT
    sta oam + CAR_LEFT_OFFSET + SPR_INDEX, Y
    lda #CAR_PALETTE_INDEX
    sta oam + CAR_LEFT_OFFSET + SPR_ATTRIBUTES, Y

    ; Right sprite
    lda #CHAR_CAR_BACK
    sta oam + CAR_RIGHT_OFFSET + SPR_INDEX, Y
    lda #CAR_PALETTE_INDEX
    sta oam + CAR_RIGHT_OFFSET + SPR_ATTRIBUTES, Y

    jmp @after_drawing
@draw_facing_right:
    ; Left sprite
    lda #CHAR_CAR_BACK
    sta oam + CAR_LEFT_OFFSET + SPR_INDEX, Y
    lda #AFLAG_FLIP_X | CAR_PALETTE_INDEX
    sta oam + CAR_LEFT_OFFSET + SPR_ATTRIBUTES, Y

    ; Right sprite
    lda #CHAR_CAR_FRONT
    sta oam + CAR_RIGHT_OFFSET + SPR_INDEX, Y
    lda #AFLAG_FLIP_X | CAR_PALETTE_INDEX
    sta oam + CAR_RIGHT_OFFSET + SPR_ATTRIBUTES, Y

@after_drawing:
    ; a car uses 2 sprites
    next_sprite
    next_sprite

    rts
.endproc

.proc draw_cars
    ldx car_draw_start_index ; car index

@loop_start:
    jsr draw_car
    
    inx
    cpx #NUMBER_OF_CARS
    bne @skip_wrap
    ldx #0
@skip_wrap:

    cpx car_draw_start_index
    bne @loop_start

; done drawing all cars
    inc car_draw_start_index
    ldx car_draw_start_index
    cpx #NUMBER_OF_CARS
    bne @skip_wrap2
    lda #0
    sta car_draw_start_index

@skip_wrap2:
    rts
.endproc