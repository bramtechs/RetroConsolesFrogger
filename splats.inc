SPLATS_COUNT = 3
SPRITES_PER_SPLAT = 2
SPLAT_SPRITE_INDEX_L = $17
SPLAT_SPRITE_INDEX_R = $19

.segment "ZEROPAGE"
next_splat: .res 1

.segment "OAM"
oam_splats: .res SPLATS_COUNT * SPRITES_PER_SPLAT * SIZE_OF_SPRITE

.segment "BSS"
splats_x: .res SPLATS_COUNT
splats_y: .res SPLATS_COUNT
splats_attribs: .res SPLATS_COUNT

next_splat_x: .res 1
next_splat_y: .res 1
next_splat_frog_index: .res 1

.segment "CODE"

.proc init_splats
    lda #0
    sta next_splat

    ldx #0
@next_splat:
    lda #$FF ; offscreen
    sta splats_y, X
    lda #0
    sta splats_x, X
    sta splats_attribs, X

    inx
    cpx #SPLATS_COUNT
    bne @next_splat

    rts
.endproc

; set next_splat_x, next_splat_y, next_splat_frog_index
.proc place_splat
    txa
    pha
    
    ldx next_splat

    lda next_splat_x
    sta splats_x, X

    lda next_splat_y
    sta splats_y, X

    lda next_splat_frog_index
    sta splats_attribs, X

    ; advance ring buffer index, wrap at SPLATS_COUNT
    inx
    cpx #SPLATS_COUNT
    bcc @skip_reset
    ldx #0
@skip_reset:
    stx next_splat

    pla
    tax

    rts
.endproc

.proc draw_splats
    ldx #0
    ldy #0

@next_splat:

    ; left sprite
    lda splats_x, X
    sta oam_splats + SPR_X, Y

    lda splats_y, X
    sta oam_splats + SPR_Y, Y

    lda #SPLAT_SPRITE_INDEX_L; sprite index
    sta oam_splats + SPR_INDEX, Y

    lda splats_attribs, X
    sta oam_splats + SPR_ATTRIBUTES, Y

    tya
    clc
    adc #4
    tay

    ; right sprite
    lda splats_x, X
    clc
    adc #8 ; offset right sprite by 1 tile
    sta oam_splats + SPR_X, Y

    lda splats_y, X
    sta oam_splats + SPR_Y, Y

    lda #SPLAT_SPRITE_INDEX_R; sprite index
    sta oam_splats + SPR_INDEX, Y

    lda splats_attribs, X
    sta oam_splats + SPR_ATTRIBUTES, Y

    tya
    clc
    adc #4
    tay

    inx
    cpx #SPLATS_COUNT
    bne @next_splat

    rts
.endproc