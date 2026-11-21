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
.byte $0F,$2D,$27,$3D ; 0 (road tiles)
.byte $0F,$01,$11,$21 ; 1 (river)
.byte $0F,$01,$11,$21 ; 
.byte $0F,$00,$10,$30 ; 

; Sprites
.byte $0F,$1A,$2A,$2B ; 0 (froggy player 1)
.byte $0F,$12,$21,$34 ; 1 (froggy player 2)
.byte $0F,$1B,$2B,$3B ; 
.byte $0F,$12,$22,$32 ; 
