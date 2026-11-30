; "struct" Car
; Byte 0: X pos
; Byte 1: Y pos
; Byte 2: speed
; Byte 3: Config flags:
;         - bit 0: left 0 / right 1
.include "spritedefs.inc"

SIZE_OF_CAR = 4
SPRITES_PER_CAR = 2
CAR_OAM_SIZE = SPRITES_PER_CAR * SIZE_OF_SPRITE

NUMBER_OF_CARS = 7

CAR_LEFT_OFFSET = 0 * SIZE_OF_SPRITE
CAR_RIGHT_OFFSET = 1 * SIZE_OF_SPRITE

CAR_PALETTE_INDEX = 2
CHAR_CAR_FRONT = $0D
CHAR_CAR_BACK = $0F

.segment "ZEROPAGE"
cars_state: .res SIZE_OF_CAR * NUMBER_OF_CARS

.segment "OAM"
oam_cars: .res CAR_OAM_SIZE * NUMBER_OF_CARS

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
    init_car 1,     120,  (16*8), 1, %00000001
    init_car 2,     160,  (16*8), 1, %00000001
    init_car 3,     100, (18*8), 1, %00000000
    init_car 4,     20,  (20*8), 1, %00000001
    init_car 5,     5,   (22*8), 1, %00000001
    init_car 6,     200, (24*8), 1, %00000000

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

.proc draw_cars
; Bother julian if draw code is fucked

    ldx #cars_state
    ldy #0

@draw_car:
    ; Update positions
    lda $01, X; y-coord
    sta oam_cars + CAR_LEFT_OFFSET + SPR_Y, Y
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_Y, Y

    lda $00, X; x-coord
    sta oam_cars + CAR_LEFT_OFFSET + SPR_X, Y
    clc
    adc #8 ; Offset by 1 tile
    sta oam_cars + CAR_RIGHT_OFFSET + SPR_X, Y

    lda 3, X; config flags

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

@after_drawing:
    txa
    clc
    adc #SIZE_OF_CAR
    tax

    tya
    clc
    adc #CAR_OAM_SIZE
    tay
    cmp #(NUMBER_OF_CARS * CAR_OAM_SIZE)
    bne @draw_car

    rts
.endproc