GAME_STATE_MENU = 0
GAME_STATE_ACTIVE = 1
GAME_STATE_GAME_OVER = 2
GAME_STATE_TRANSITIONING = 3

SCREEN_TILE_WIDTH = $20
UI_BUTTON_OFFSET = 0

SELECTION_MAX = 1

PLAYER_AMOUNT_MAX = 2 ; literally only used here rn lol
SCORE_DIGITS = 5

TITLE_ROW_START = $C0
TITLE_ROW_END = $F0

TITLE_COLUMN_START = $00
TITLE_COLUMN_END = $0F

TITLE_WIDTH = TITLE_COLUMN_END - TITLE_COLUMN_START
TITLE_HEIGHT = ((TITLE_ROW_END-TITLE_ROW_START)>>4)

TITLE_POSITION_X = (SCREEN_TILE_WIDTH/2)-(TITLE_WIDTH/2);-(SCREEN_TILE_WIDTH/2)
TITLE_POSITION_Y = $04

GAME_OVER_HEIGHT = $06
START_HINT_HEIGHT = $16

BUTTONS_X = $0A
BUTTONS_Y = TITLE_POSITION_Y + TITLE_HEIGHT + $03

RESULTS_X = $07

HUD_BORDER_OFFSET = $02

; TODO: move to a better spot

UI_DIRTY = %10000000
STATE_DIRTY = %01000000

.segment "ZEROPAGE"
flicker_counter: .res 1
dirty_flags: .res 1
selection: .res 1
game_status: .res 1
next_status: .res 1
lives: .res 2
scores: .res SCORE_DIGITS * (PLAYER_AMOUNT_MAX + 1) ; +1 for the high score counter

highest_scoring_player: .res 1


.segment "CODE"
.mac move_ppu column, row
    .define __ppuaddr $2000 + ((row) * SCREEN_TILE_WIDTH) + (column)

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

.define get_size(name) <((.ident(.concat(.string(name), "_end")) - .ident(.string(name))))


.proc draw_score ; Y should be the player index
    tya
    pha

    lda #0
    iny ; counter first decrement
    @mult_begin:
        dey
        beq @mult_end ; if index is 0, no need to add the offset (again)
        
        clc
        adc #SCORE_DIGITS

        jmp @mult_begin
    @mult_end:
    ldx #SCORE_DIGITS
    
    clc
    adc #(SCORE_DIGITS-1) ; offset to the end
    tay
    @score_loop:
        lda scores, y
        clc
        adc #TILE_DIGIT_ZERO
        sta PPU_VRAM_IO
        
        dey
        dex
        bne @score_loop
    
    pla
    tay
    rts
.endproc

.proc draw_filled
    :
        cpx #0
        beq :+
            lda #TILE_UI_FROG
            sta PPU_VRAM_IO
        dex
        jmp :-   
    :
    rts
.endproc
.proc draw_empty
    :
        cpx #0
        beq :+
            lda #TILE_UI_FLY
            sta PPU_VRAM_IO
        dex
        jmp :-   
    :
    rts
.endproc

.proc draw_lives ; Y should be player index
    tya
    and #1 ; is odd, draw reverse
    bne @odd

    @even:
        lda lives, y
        tax
        jsr draw_filled

        lda #FROGGY_LIVES_MAX
        sec
        sbc lives, y
        tax
        jsr draw_empty
        rts
    @odd:
        lda #FROGGY_LIVES_MAX
        sec
        sbc lives, y
        tax
        jsr draw_empty

        lda lives, y
        tax
        jsr draw_filled
        rts
    
    lda lives, y
    tax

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
            cpx #FROGGY_LIVES_MAX
            bne @live_loop
        @live_loop_end:

    rts
.endproc

.proc draw_hud
    ;lda #3
    ;sta lives
    ;sta lives+1
    lda players_amount
    cmp #1
    bne @2p_mode
        move_ppu HUD_BORDER_OFFSET, 0
        ldy #0
        jsr draw_score

        move_ppu HUD_BORDER_OFFSET, 1
        jsr draw_lives

        move_ppu (SCREEN_TILE_WIDTH - SCORE_DIGITS - get_size { txt_hi } ) - HUD_BORDER_OFFSET, 0
        draw_text txt_hi, x

        ldy #PLAYER_AMOUNT_MAX
        jsr draw_score
        
        rts

    @2p_mode:
        move_ppu HUD_BORDER_OFFSET, 0
        ldy #0
        jsr draw_score

        move_ppu HUD_BORDER_OFFSET, 1
        jsr draw_lives

        move_ppu SCREEN_TILE_WIDTH-SCORE_DIGITS-HUD_BORDER_OFFSET, 0
        ldy #1
        jsr draw_score

        move_ppu SCREEN_TILE_WIDTH-FROGGY_LIVES_MAX-HUD_BORDER_OFFSET, 1
        ldy #1
        jsr draw_lives
        rts
.endproc


.mac fill_row first_column, last_column
    ldx #(first_column)
    :
    stx PPU_VRAM_IO
    txa
    inx
    and #$0F
    cmp #(last_column)
    bne :-
.endmac

.proc draw_title ; uses hardcoded positions, idc, it's an nes game
    move_ppu TITLE_POSITION_X, TITLE_POSITION_Y
    fill_row $C0, TITLE_COLUMN_END
    
    move_ppu TITLE_POSITION_X, TITLE_POSITION_Y+1
    fill_row $D0, TITLE_COLUMN_END

    move_ppu TITLE_POSITION_X, TITLE_POSITION_Y+2
    fill_row $E0, TITLE_COLUMN_END

    move_ppu TITLE_POSITION_X, TITLE_POSITION_Y+3
    fill_row $F0, TITLE_COLUMN_END
    rts
.endproc

.proc draw_menu
    jsr draw_title

    ldy #0
    move_ppu BUTTONS_X, BUTTONS_Y
    draw_selector 0
    draw_text txt_1player, x

    move_ppu BUTTONS_X, BUTTONS_Y+2
    draw_selector 1
    draw_text txt_2player, x
    rts
.endproc



.proc draw_game_over
    move_ppu (SCREEN_TILE_WIDTH/2 - (get_size { txt_pressstart } / 2)), START_HINT_HEIGHT
    draw_text txt_pressstart, x

    lda players_amount
    cmp #1
    beq :+
        jmp @multiplayer
    :
    
    @singleplayer:
        ; lonely mode
        
        move_ppu (SCREEN_TILE_WIDTH/2 - (get_size { txt_gameover } / 2)), GAME_OVER_HEIGHT
        draw_text txt_gameover, x


        move_ppu RESULTS_X, GAME_OVER_HEIGHT + $06
        draw_text txt_score, x
        ldy #0
        jsr draw_score

        move_ppu RESULTS_X, GAME_OVER_HEIGHT + $07
        lda highest_scoring_player
        beq @beat_high_score
            ; did not
            draw_text txt_hiscore, x
            ldy #PLAYER_AMOUNT_MAX
            jsr draw_score
            rts
        @beat_high_score:
            draw_text txt_hiscore_reached, x
            rts
    @multiplayer:
        ; friendslop mode
        ;jsr check_winning_player
        
        lda highest_scoring_player
        tay
        cpy #$FF
        beq @everyone_lost
            move_ppu (SCREEN_TILE_WIDTH/2 - .strlen("PLAYER X WIN")/2), GAME_OVER_HEIGHT
            draw_text txt_player, x
            tya ; bring winning player back
            clc
            adc #(TILE_DIGIT_ZERO+1) ; the +1 is because players would cry when they see 0 indexed things
            sta PPU_VRAM_IO
            draw_text txt_win, x
            
            move_ppu (SCREEN_TILE_WIDTH/2 - (2*SCORE_DIGITS + get_size { txt_scoresep }) / 2), GAME_OVER_HEIGHT+2
            ldy #0
            jsr draw_score
            draw_text txt_scoresep, x
            ldy #1
            jsr draw_score

            rts
        @everyone_lost:
            move_ppu (SCREEN_TILE_WIDTH/2 - (get_size { txt_tie } / 2)), GAME_OVER_HEIGHT
            draw_text txt_tie, x
            rts

.endproc


.proc check_high_score ; yes, I just copy pasted the winning player score
    ldy #SCORE_DIGITS-1
    @score_loop:
        lda scores, y
        cmp scores + (PLAYER_AMOUNT_MAX * SCORE_DIGITS), y
        bcc @did_not_beat
        bne @beat
        dey
        bpl @score_loop ; they're the same so gotta check next digit
        
        jmp @did_not_beat
        rts
    @beat:
        lda #0
        sta highest_scoring_player
        
        txa
        pha
        tya
        pha ; forgot to push these oops

        ldx #0
        ldy #(PLAYER_AMOUNT_MAX * SCORE_DIGITS)
        @push_loop:
            lda scores, x
            sta scores, y
            inx
            iny
            cpx #SCORE_DIGITS
            bne @push_loop

        pla
        tay
        pla
        tax

        rts
    @did_not_beat:
        lda #PLAYER_AMOUNT_MAX
        sta highest_scoring_player
        rts
.endproc

.proc check_winning_player ; just hardcoding the player count atp because I don't think I could make it more dynamic without adding 500 more instructions
    ldy #SCORE_DIGITS-1
    @score_loop:
        lda scores, y
        cmp scores + SCORE_DIGITS, y
        bcc @player2_won
        bne @player1_won
        dey
        bpl @score_loop ; they're the same so gotta check next digit
        
        lda #$FF; just putting some invalid value for a tie
        sta highest_scoring_player
        rts
    @player1_won:
        lda #0
        sta highest_scoring_player
        rts
    @player2_won:
        lda #1
        sta highest_scoring_player
        rts
.endproc

.proc init_scores
    lda #0
    ldx #(SCORE_DIGITS * PLAYER_AMOUNT_MAX)
    @score_loop:
        dex
        sta scores, x
        bne @score_loop ; z SHOULDNT have been reset by sta

    rts
.endproc

; A is the score you want to add
; Y is the score digit offset (just make sure it's under SCORE_DIGITS)
; X should be the froggy index
.proc add_score
    pha ; push target score onto stack
    txa
    pha
    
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
    tay ; Y is digit offset WITH player (stop using it for carry checks you dumb fuck)
    pla 
    tax
    pla
    
    @put_digit:
    clc
    adc scores, y
    cmp #10
    bcc @put ; no carry
        ; yes carry
        sbc #10
        sta scores, y ; store the remainder or whatever it's called
        
        iny
        lda #1
        jmp @put_digit ; propgate
    @put:
    sta scores, y
    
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
    and #(PAD_DOWN | PAD_SELECT)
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

.mac move_offscreen oam_addr, sprite_count
    ldx #(sprite_count)
    ldy #0
    :
        lda #$FF ; offscreen y
        sta oam_addr + SPR_Y, y
        tya
        clc
        adc #SIZE_OF_SPRITE
        tay
        dex
        bne :-
.endmac

.proc init_game_over
    lda players_amount
    cmp #1
    beq :+
        jsr check_winning_player
        jmp @move_offscreen
    :
        jsr check_high_score

    @move_offscreen:
    move_offscreen oam_cars, (NUMBER_OF_CARS*SPRITES_PER_CAR)
    move_offscreen oam_splats, (SPLATS_COUNT*SPRITES_PER_SPLAT)
    move_offscreen oam_froggy, (PLAYER_AMOUNT_MAX*SPRITES_PER_FROGGY)
    rts
.endproc

.proc update_game_over
    ;lda #1
 	;sta nmi_ready

    lda buttons_pressed
    and #(PAD_START | PAD_SELECT)
    beq :+
        lda #GAME_STATE_TRANSITIONING
        sta game_status
        lda #GAME_STATE_MENU
        sta next_status
        

        lda #2
        sta nmi_ready
    :
    rts
.endproc

.proc heal_everyone
    ldy #0
    @player_loop:
        lda lives, y
        cmp #FROGGY_LIVES_MAX
        beq @skip_healing
            sec
            adc #0
            sta lives, y
        @skip_healing:
        iny
        cpy players_amount
        bne @player_loop
    rts
.endproc

.segment "RODATA"
make_string txt_temp_score, "00000"

make_string txt_1player, "SOLO"
make_string txt_2player, "VERSUS"

make_string txt_gameover, "GAME OVER"

make_string txt_hiscore, "HI SCORE:"
make_string txt_hiscore_reached, "NEW HI SCORE!"

make_string txt_player, "PLAYER"
make_string txt_win, " WIN"
make_string txt_tie, "GAME TIE"
make_string txt_pressstart, "PRESS START"
make_string txt_hi, "HI"
make_string txt_score, "SCORE:"

make_string txt_scoresep, " -"