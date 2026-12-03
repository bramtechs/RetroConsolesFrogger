.segment "CODE"

; --- engine settings ---
FAMISTUDIO_CFG_EXTERNAL       = 1
FAMISTUDIO_CFG_PAL_SUPPORT    = 1
FAMISTUDIO_CFG_NTSC_SUPPORT   = 1
FAMISTUDIO_CFG_DPCM_SUPPORT   = 1
FAMISTUDIO_DPCM_OFF           = $c000 ; must match the DPCM segment in frogger.cfg
FAMISTUDIO_CFG_SFX_SUPPORT    = 1
FAMISTUDIO_CFG_SFX_STREAMS    = 2 ; amount of sfx that can play at once
FAMISTUDIO_CFG_EQUALIZER      = 0
FAMISTUDIO_USE_VOLUME_TRACK   = 0
FAMISTUDIO_USE_PITCH_TRACK    = 0
FAMISTUDIO_USE_SLIDE_NOTES    = 1
FAMISTUDIO_USE_VIBRATO        = 0
FAMISTUDIO_USE_ARPEGGIO       = 0
FAMISTUDIO_CFG_SMOOTH_VIBRATO = 0
FAMISTUDIO_USE_RELEASE_NOTES  = 0

; --- tell the engine which of our segments to use ---
.define FAMISTUDIO_CA65_ZP_SEGMENT   ZEROPAGE
.define FAMISTUDIO_CA65_RAM_SEGMENT  BSS
.define FAMISTUDIO_CA65_CODE_SEGMENT CODE

; --- include engine, then sfx, then music (order is important) ---
.include "famistudio_ca65.inc"
.include "sfx.inc"
.include "music.inc"

; --- sound effect numbers (position in the FamiStudio SFX export) ---
SFX_JUMP = 0
SFX_BUMP = 1

; --- DPCM sample numbers (position in sfx_samples, starts at 1) ---
SAMPLE_SQUASH = 1
SAMPLE_DROP = 2

; --- music numbers (position in the FamiStudio SFX export) ---
MUSIC_MAIN = 0

;*****************************************************************
; sound_init - start the engine
; Call once from reset, before the NMI is enabled
;*****************************************************************
.segment "CODE"
.proc sound_init
	lda #0 ; 1 = NTSC, 0 = PAL
	ldx #<music_data_frogger_music
	ldy #>music_data_frogger_music
	jsr famistudio_init

	; use our own DPCM sample table instead of the one from the song
	lda #<(sfx_samples - 4)
	sta famistudio_dpcm_list_lo
	lda #>(sfx_samples - 4)
	sta famistudio_dpcm_list_hi

	ldx #<sounds ; sound effect table from jump-sfx.inc
	ldy #>sounds
	jsr famistudio_sfx_init
	rts
.endproc

;*****************************************************************
; sound_update - advance the engine by one frame
; Call once per frame from the NMI
;*****************************************************************
.segment "CODE"
.proc sound_update
	jsr famistudio_update
	rts
.endproc

;*****************************************************************
; play_jump_sfx - play the jump sound
; A is changed, X and Y are saved and restored
;*****************************************************************
.segment "CODE"
.proc play_jump_sfx
	tya
	pha
	txa
	pha

	lda #SFX_JUMP
	ldx #FAMISTUDIO_SFX_CH0
	jsr famistudio_sfx_play

	pla
	tax
	pla
	tay
	rts
.endproc

.proc play_bump_sfx
	tya
	pha
	txa
	pha

	lda #SFX_BUMP
	ldx #FAMISTUDIO_SFX_CH0
	jsr famistudio_sfx_play

	pla
	tax
	pla
	tay
	rts
.endproc

;*****************************************************************
; play_squash_sfx - play the squash sample (DPCM)
; A is changed, X and Y are saved and restored
;*****************************************************************
.proc play_squash_sfx
	tya
	pha
	txa
	pha

	lda #SAMPLE_SQUASH
	jsr famistudio_sfx_sample_play

	pla
	tax
	pla
	tay
	rts
.endproc

;*****************************************************************
; play_drop_sfx - play the drop sample (DPCM)
; A is changed, X and Y are saved and restored
;*****************************************************************
.proc play_drop_sfx
	tya
	pha
	txa
	pha

	lda #SAMPLE_DROP
	jsr famistudio_sfx_sample_play

	pla
	tax
	pla
	tay
	rts
.endproc

;*****************************************************************
; play_music - start a song
; A = song number
; A is changed; X and Y are saved and restored.
;*****************************************************************
.segment "ZEROPAGE"
sound_temp: .res 1

.segment "CODE"
.proc play_music
	sta sound_temp              ; remember the song number
	tya
	pha
	txa
	pha

	lda sound_temp              ; get the song number back
	jsr famistudio_music_play

	pla
	tax
	pla
	tay
	rts
.endproc

.segment "CODE"
