GAME_STATE_MENU = 0
GAME_STATE_ACTIVE = 1
GAME_STATE_GAME_OVER = 2
GAME_STATE_TRANSITIONING = 3

SCREEN_TILE_WIDTH = $20
UI_BUTTON_OFFSET = 0

SELECTION_MAX = 1

; TODO: move to a better spot

UI_DIRTY = %10000000
STATE_DIRTY = %01000000

.segment "ZEROPAGE"
dirty_flags: .res 1
selection: .res 1
game_status: .res 1
next_status: .res 1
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

; TODO: optimize if needed
.mac draw_selector current_index
    lda selection
    cmp #current_index
    bne :+
        lda #TILE_UI_FROG ; is selected 
        jmp :++
    :
        lda #TILE_UI_FLY ; is not selected
    :
    sta PPU_VRAM_IO
.endmac

.mac make_string name, literal
    name:
    .asciiz literal
    .ident(.concat(.string(name), "_end")):
.endmac
.define get_size(name) (.ident(.concat(.string(name), "_end")) - .ident(.string(name)))

.segment "CODE"
.proc draw_hud
    ;lda #3
    ;sta lives
    ;sta lives+1

    ldy #0

    move_ppu 0, 0
    draw_text txt_temp_score, x
    
    move_ppu 0, 1

    @draw_lives:
        ldx #0
        @live_loop:
            txa ; get current life index
            cmp lives, y ; is current life index greater than lives?
            bcs @no_life

            @has_life:
                lda #TILE_UI_FROG
                jmp @end_life
            @no_life:
                lda #TILE_UI_FLY
            @end_life:
            sta PPU_VRAM_IO
            
            inx
            cpx #FROGGY_1P_LIVES_MAX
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
    rts
.endproc

.proc draw_menu
    ldy #0
    move_ppu $00, $08

    draw_selector 0
    draw_text txt_1player, x

    move_ppu $00, $0A
    
    draw_selector 1
    draw_text txt_2player, x
    rts
.endproc

.proc draw_game_over
    
.endproc

.proc select_mode
    lda selection
    bne @twoplayer

    @singleplayer:
        lda #1
        sta players_amount
        jmp @selection_end
    @twoplayer:
        lda #2
        sta players_amount
    @selection_end:
    rts
.endproc

.proc update_selection
    lda buttons_pressed
    and #PAD_UP
    beq :++
        ldx selection
        bne :+ ; Is selection 0?
            ldx #(SELECTION_MAX+1)
        :
        dex
        stx selection

        lda dirty_flags
		ora #UI_DIRTY
		sta dirty_flags

        jmp @end
    :
    lda buttons_pressed
    and #PAD_DOWN
    beq :++
        ldx selection
        inx
        txa
        cmp #(SELECTION_MAX+1)
        bne :+ ; Is selection 0?
            ldx #0
        :
        stx selection

        lda dirty_flags
		ora #UI_DIRTY
		sta dirty_flags
    :

    lda buttons_pressed
    and #PAD_START
    beq :+
        lda #GAME_STATE_TRANSITIONING
        sta game_status
        lda #GAME_STATE_ACTIVE
        sta next_status
        
        ; Disable rendering
        lda #2
        sta nmi_ready
        jsr select_mode
        ; jsr initialize_state ; very dangerous
    :
    ; Enable rendering yay
    lda #1
 	sta nmi_ready
    @end:
    rts
.endproc

.proc update_game_over
    lda #1
 	sta nmi_ready

    jmp reset
    rts
.endproc

make_string txt_temp_score, "00000"

make_string txt_1player, "1-P"
make_string txt_2player, "2-P"