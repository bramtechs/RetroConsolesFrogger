GAME_STATE_MENU = 0
GAME_STATE_ACTIVE = 1
GAME_STATE_GAME_OVER = 2
GAME_STATE_TRANSITIONING = 3

SCREEN_TILE_WIDTH = $20
UI_BUTTON_OFFSET = 0

SELECTION_MAX = 1

PLAYER_AMOUNT_MAX = 2 ; literally only used here rn lol
SCORE_DIGITS = 5

; TODO: move to a better spot

UI_DIRTY = %10000000
STATE_DIRTY = %01000000

.segment "ZEROPAGE"
dirty_flags: .res 1
selection: .res 1
game_status: .res 1
next_status: .res 1
lives: .res 2
scores: .res SCORE_DIGITS * PLAYER_AMOUNT_MAX


.segment "CODE"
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

.proc draw_score ; Y should be the player index
    tya
    pha

    iny ; counter first decrement
    @mult_begin:
        dey
        beq @mult_end ; if index is 0, no need to add the offset (again)
        
        clc
        adc #SCORE_DIGITS

        jmp @mult_begin
    @mult_end:
    tay
    
    ldx #SCORE_DIGITS

    @score_loop:
        lda scores, y
        adc #TILE_DIGIT_ZERO
        sta PPU_VRAM_IO
        
        dey
        dex
        bne @score_loop
    
    pla
    tay
    rts
.endproc

.proc draw_hud
    ;lda #3
    ;sta lives
    ;sta lives+1
    move_ppu 0, 0

    ; TODO: move to proc
    ldy #SCORE_DIGITS
    @score_begin:
    lda scores, y
    clc
    adc #TILE_DIGIT_ZERO
    sta PPU_VRAM_IO
    dey
    bne @score_begin
    @score_end:

    ;jsr draw_score
    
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
    rts
.endproc

.segment "CODE"
; A is the score you want to add
; Y is the score digit offset (just make sure it's under SCORE_DIGITS)
; X should be the froggy index (should be pushed onto the stack and popped afterwards though)
.proc add_score
    pha ; push target score onto stack
    
    @add_begin:
    tya
    inx ; counter first decrement
    @mult_begin:
        dex
        beq @mult_end ; if index is 0, no need to add the offset (again)
        
        clc
        adc #SCORE_DIGITS

        jmp @mult_begin
    @mult_end:
    tay
    pla
    
    @put_digit:
    clc
    adc scores, y
    sta scores, y

    ; 08 + 3
    ; 0(11) - 10
    ; 11
    sec
    sbc #10
    bcc :+ ; digit - 10 overflows? good, else set to 0 and add 1 to next digit
        sta scores, y ; put remainder (or whatever you call it) back in this digit
        lda #1
        iny
        jmp @put_digit
    :
    lda #UI_DIRTY
    ora dirty_flags
    sta dirty_flags ; mark UI as dirty (else it won't update draw)
    rts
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