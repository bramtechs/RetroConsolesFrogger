
OAM_CARS_START = oam + 4

.proc init_cars
    lda #40
    sta OAM_CARS_START + 0; y-coord
    lda #$00B0
    sta OAM_CARS_START + 1; tile to use

; Bits 0–1—Indicates which of the four sprite color palette tables to use 
; Bit  5—Indicates whether this sprite has priority over the background
; Bit  6—Indicates whether to flip the sprite pattern horizontally
; Bit  7—Indicates whether to flip the sprite pattern vertically
    lda #%00001100
    sta OAM_CARS_START + 2; attributes as explained above

    lda #60
    sta OAM_CARS_START + 3; x coordinate
    rts
.endproc

.proc move_cars

.endproc