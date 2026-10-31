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

ATTRIB_X = $03 ; Sprite X (left)
ATTRIB_Y = $00 ; Sprite Y (top + 1)
ATTRIB_PATTERN = $01 ; Sprite pattern
ATTRIB_ATTRIBUTES = $02 ; Sprite attribute

.mac assert_in_sprite_range sprite_addr
    .assert sprite_addr < $0100, error, "Sprite address out of range"
.endmac

.mac load_sprite index, offset ; Assumes Y/X is incremented by 4 every time when substituting index for it
	.assert offset <= $03, error, "Offset out of range"
	.if .xmatch({index}, x) || .xmatch({index}, y)
		lda oam + (offset), index ; Assumes Y/X are incremented by 4 every time
	.else
		assert_in_sprite_range ((index * 4) + offset) ; Check if value is in range
    	lda oam + ((index * 4) + offset)
	.endif
.endmac

.mac store_sprite index, offset, value ; Assumes Y/X is incremented by 4 every time when substituting index for it
    .ifnblank value
    lda value ; Load value into A if provided
    .endif

    .assert offset <= $03, error, "Offset out of range"
	.if .xmatch({index}, x) || .xmatch({index}, y)
		sta oam + (offset), index
	.else
		assert_in_sprite_range ((index * 4) + offset) ; Check if value is in range
    	sta oam + ((index * 4) + offset)
	.endif
.endmac


.mac froggy_look direction
    ; 0 = TL, 1 = BL
    ; 2 = TR, 2 = BR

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