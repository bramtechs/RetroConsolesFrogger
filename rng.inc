
.segment "ZEROPAGE"
rng_seed: .res 1

.segment "CODE"

.proc init_random
    lda $67; start seed. shouldn't be zero
    sta rng_seed
    rts
.endproc

; random number is placed in accumulator, register A
; adapted from https://codebase.c64.org/doku.php?id=base:small_fast_8-bit_prng
.proc next_random_byte
    lda rng_seed
    beq @do_eor
    asl
    beq @no_eor ; if the input was $80, skip the EOR
    bcc @no_eor
@do_eor:
    eor #$1d
@no_eor:
    sta rng_seed
    rts
.endproc