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

SIZE_OF_SPRITE = 4 ; 4 OAM bytes

SPR_X = $03 ; Sprite X (left)
SPR_Y = $00 ; Sprite Y (top + 1)
SPR_INDEX = $01 ; Sprite index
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


.segment "RODATA"
default_palette:
; Backgrounds
pal_tile_0: .byte $0F,$2D,$28,$3D ; 0 (road tiles)
pal_tile_1: .byte $0F,$21,$11,$17 ; 1 (river & log)
pal_tile_2: .byte $0F,$09,$19,$16 ; 2 (grass)
pal_tile_3: .byte $0F,$27,$17,$07 ; 3 (nest)

; Sprites
pal_sprite_0: .byte $0F,$1A,$2A,$20 ; 0 (froggy player 1)
pal_sprite_1: .byte $0F,$17,$27,$34 ; 1 (froggy player 2)
pal_sprite_2: .byte $0F,$37,$16,$3D ; 2 (cars)
pal_sprite_3: .byte $0F,$12,$22,$32 ; 
