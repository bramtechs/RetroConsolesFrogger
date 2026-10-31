; OAM
; Byte 0: Sprite Top Y (delayed by 1 scanline)
; Byte 1: Tile index
; Byte 2:
; 76543210 - Attributes
; ||||||||
; ||||||++- Palette (4 to 7) of sprite
; |||+++--- Unimplemented (read 0)
; ||+------ Priority (0: in front of background; 1: behind background)
; |+------- Flip sprite horizontally
; +-------- Flip sprite vertically
; Byte 3: Sprite Left X (use PPUMASK for left clipping)

AFLAG_PALETTE = %00000011
AFLAG_PRIORITY = %00100000
AFLAG_FLIP_X = %01000000
AFLAG_FLIP_Y = %10000000

SPR_X = $03 ; Sprite X (left)
SPR_Y = $00 ; Sprite Y (top + 1)
SPR_PATTERN = $01 ; Sprite pattern
SPR_ATTRIBUTES = $02 ; Sprite attribute

.mac load_sprite index, offset ; Assumes Y/X is incremented by 4 every time when substituting index for it
	.assert offset <= $03, error, "Offset out of range"
	.if .xmatch({index}, x) || .xmatch({index}, y)
		lda oam + (offset), index ; Assumes Y/X are incremented by 4 every time
	.else
    	lda oam + ((index * 4) + offset)
	.endif
.endmac

.mac load_sprite_at addr, offset
	.assert (addr) >= oam && addr < oam + $FF, error, "Specified address not in OAM"
	load_sprite ((addr)-oam), offset
.endmac

.mac store_sprite_at addr, offset, value
	.assert (addr) >= oam && addr < oam + $FF, error, "Specified address not in OAM"
	store_sprite ((addr)-oam), offset, value
.endmac

.mac store_sprite index, offset, value ; Assumes Y/X is incremented by 4 every time when substituting index for it
    .ifnblank value
    lda value ; Load value into A if provided
    .endif

    .assert offset <= $03, error, "Offset out of range"
	.if .xmatch({index}, x) || .xmatch({index}, y)
		sta oam + (offset), index
	.else
    	sta oam + ((index * 4) + offset)
	.endif
.endmac

; TODO: maybe this macro should be moved to froggy.inc
.mac froggy_look direction
    ; 0 = TOP_LEFT, 2 = TOP_RIGHT
    ; 1 = BOTTOM_LEFT, 3 = BOTTOM_RIGHT

    .if .xmatch(direction, LEFT)
        ; TODO
	    store_sprite 0, SPR_PATTERN, #2
	    store_sprite 0, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite 1, SPR_PATTERN, #2
	    store_sprite 1, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)

	    store_sprite 2, SPR_PATTERN, #3
	    store_sprite 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite 3, SPR_PATTERN, #3
	    store_sprite 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_X | AFLAG_FLIP_Y)
    .elseif .xmatch(direction, RIGHT)
	    store_sprite 0, SPR_PATTERN, #3
	    store_sprite 0, SPR_ATTRIBUTES, #0

	    store_sprite 1, SPR_PATTERN, #3
	    store_sprite 1, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

	    store_sprite 2, SPR_PATTERN, #2
	    store_sprite 2, SPR_ATTRIBUTES, #0

	    store_sprite 3, SPR_PATTERN, #2
	    store_sprite 3, SPR_ATTRIBUTES, #AFLAG_FLIP_Y
    .elseif .xmatch(direction, DOWN)
	    store_sprite 0, SPR_PATTERN, #1
	    store_sprite 0, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

	    store_sprite 1, SPR_PATTERN, #0
	    store_sprite 1, SPR_ATTRIBUTES, #AFLAG_FLIP_Y

	    store_sprite 2, SPR_PATTERN, #1
	    store_sprite 2, SPR_ATTRIBUTES, #(AFLAG_FLIP_Y | AFLAG_FLIP_X)

	    store_sprite 3, SPR_PATTERN, #0
	    store_sprite 3, SPR_ATTRIBUTES, #(AFLAG_FLIP_Y | AFLAG_FLIP_X)
    .elseif .xmatch(direction, UP)
	    store_sprite 0, SPR_PATTERN, #0
	    store_sprite 0, SPR_ATTRIBUTES, #0

	    store_sprite 1, SPR_PATTERN, #1
	    store_sprite 1, SPR_ATTRIBUTES, #0

	    store_sprite 2, SPR_PATTERN, #0
	    store_sprite 2, SPR_ATTRIBUTES, #AFLAG_FLIP_X

	    store_sprite 3, SPR_PATTERN, #1
	    store_sprite 3, SPR_ATTRIBUTES, #AFLAG_FLIP_X
	.else
		.assert 0, warning, "Invalid direction given"
    .endif
.endmac


.segment "RODATA"
default_palette:
; Backgrounds
.byte $0F,$28,$0E,$2D ; 0 (road tiles)
.byte $0F,$09,$19,$29 ; 
.byte $0F,$01,$11,$21 ; 
.byte $0F,$00,$10,$30 ; 

; Sprites
.byte $0F,$1A,$2A,$2B ; 0 (froggy)
.byte $0F,$14,$24,$34 ; 
.byte $0F,$1B,$2B,$3B ; 
.byte $0F,$12,$22,$32 ; 
