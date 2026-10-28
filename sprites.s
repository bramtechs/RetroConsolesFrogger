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

DMA = $0200

SPR_X = $03 ; Sprite X (left)
SPR_Y = $00 ; Sprite Y (top + 1)
SPR_TILE_IDX = $01 ; 
SPR_ATTR = $02 ; Sprite attribute

.mac assert_in_sprite_range sprite_addr
    .assert sprite_addr < $0100, error, "Sprite address out of range"
.endmac

.mac load_sprite index, offset
    assert_in_sprite_range ((index * 4) + offset) ; Check if value is in range

    lda DMA + ((index * 4) + offset)
.endmac

.mac store_sprite index, offset, value
    assert_in_sprite_range ((index * 4) + offset)

    .ifnblank value
    lda value ; Load value into A if provided
    .endif
    sta DMA + ((index * 4) + offset)
.endmac