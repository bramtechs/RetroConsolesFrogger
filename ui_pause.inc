; parts adapted from background.inc

.segment "ZEROPAGE"
was_paused: .res 1

.segment "CODE"

.proc draw_pause_hud
    lda paused
    cmp was_paused
    ; pause didn't change so no need to redraw (we are really stretching our NMI cycles...)
    beq @done
    sta was_paused

    ; Reset PPU write toggle, then point VRAM address at nametable 0
    lda PPU_STATUS

    ; PPU_VRAM_ADDRESS2 is 16-bit so we set high and low bit
    lda #$20
    sta PPU_VRAM_ADDRESS2
    lda #$0C
    sta PPU_VRAM_ADDRESS2

    ldx #0
    ldy paused
@next_letter:
    lda text_paused, X
    
    cmp #0; \0
    beq @done

    ; draw blank / erase if unpaused
    cpy #0
    bne @commit_tile
    lda #0
@commit_tile:
    sta PPU_VRAM_IO
    inx
    jmp @next_letter
@done:
    rts
.endproc

.segment "RODATA"
make_string text_paused, "PAUSED"