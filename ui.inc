GAME_STATE_MENU = 0
GAME_STATE_ACTIVE = 1
GAME_STATE_GAME_OVER = 2

SELECTION_SPRITE = $1F

SCREEN_TILE_WIDTH = $20
UI_BUTTON_OFFSET = 0

SELECTION_MAX = 1

; TODO: move to a better spot

UI_DIRTY = %10000000

SCORE_DIRTY = %00000001
MENU_DIRTY = %00000010


.segment "ZEROPAGE"
dirty_flags: .res 1
selection: .res 1
game_status: .res 1
lives: .res 2

.mac move_ppu column, row
    .define __ppuaddr $2000 + (row * SCREEN_TILE_WIDTH) + column

    lda PPU_STATUS
 	lda #.hibyte(__ppuaddr)
 	sta PPU_VRAM_ADDRESS2
 	lda #.lobyte(__ppuaddr)
 	sta PPU_VRAM_ADDRESS2

    .undef __ppuaddr
.endmac

.mac draw_text string_addr, iterator
    .if .xmatch(iterator, x)
        ldx #0
    .elseif .xmatch(iterator, y)
        ldy #0
    .else
        .assert 0, error, "Invalid iterator given"
    .endif
    :
    lda string_addr, iterator
    sta PPU_VRAM_IO
    .if .xmatch(iterator, x)
        inx
    .elseif .xmatch(iterator, y)
        iny
    .endif
    cmp #0
    bne :-
.endmac

.mac make_string name, literal
    name:
    .asciiz literal
    .ident(.concat(.string(name), "_end")):
.endmac
.define get_size(name) (.ident(.concat(.string(name), "_end")) - .ident(.string(name)))

.segment "CODE"
.proc draw_hud
    lda #3
    sta lives
    sta lives+1

    ldy #0

    move_ppu 0, 0
    draw_text txt_temp_score, x
    
    move_ppu 0, 1

    @draw_lives:
        lda lives, y
        beq @live_loop_end ; Player is dead
        tax
        @live_loop:
            lda #SELECTION_SPRITE
            sta PPU_VRAM_IO
            dex
            bne @live_loop
        @live_loop_end:
    
    iny
    tya
    cmp players_amount
    
    beq :+
        lda #$20
        sta PPU_VRAM_ADDRESS2
        lda #(2*SCREEN_TILE_WIDTH)
        clc
        sbc lives, y
        sta PPU_VRAM_ADDRESS2

        jmp @draw_lives
    :

    move_ppu <(SCREEN_TILE_WIDTH-get_size{txt_temp_score}), 0
    ldx #0
    draw_text txt_temp_score, x

    rts
.endproc

.proc draw_menu
    ldy #0
    move_ppu $00, $08
    
    draw_text txt_1player, x

    move_ppu $00, $0A
    draw_text txt_1player, x
    rts
.endproc

make_string txt_temp_score, "00000"

make_string txt_1player, "1-P"
make_string txt_2player, "2-P"