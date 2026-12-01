; Test ROM 2 of the spec's M0: can the chart give every sector its own
; colour? A lab kit cartridge with a title and one room. The room copies a
; kernel into two RAM banks and runs it from there; see ck_image.inc. The
; title (title.inc) is room 0, in place of the kit's menu.

        processor 6502

SLICES          = 16
SL_MENU         = 0             ; the title, room 0
SL_SQUARES      = 1
SL_DATA         = 2
SL_CHART        = 3             ; the room's code
SL_CKA          = 4             ; the RAM image: kernel code, then map rows 1-4
SL_CKB          = 5             ; map rows 5-8, at the same place in the image

; Both of the kit's pictures, chosen on the title: scanlines (at power on),
; or flicker. The chart's own kernel always flickers; see chart.inc.
KIT_DISPLAY_SWITCH = 1
; Nothing here multiplies or draws shaded squares: their room in the fixed
; slice goes to the title's kernel.
KIT_NO_MULTIPLY = 1
KIT_NO_CELLS    = 1
KIT_NO_MULSA    = 1

        include "kit_defs.inc"

ROOM_CHART      = 1
BANK_A          = 1             ; RAM banks: 0 is the kit's picture
BANK_B          = 2

        org ROOMZP
picture ds 1                    ; the player's choice: 0 scanlines, 1 flicker
ROOMZP2
        org ROOMZP2
        include "title_zp.inc"
MENUZP_END
        org ROOMZP2
        include "chart_zp.inc"
CHARTZP_END
        IF MENUZP_END > $F4 || CHARTZP_END > $F4
            ECHO "a room's variables leave under 12 bytes for the stack"
            ERR
        ENDIF

        seg code

        org SL_MENU * $800
        rorg $F000
        include "title.inc"
        ECHO "slice 0, the title:", [$F800 - *]d, "bytes free"

        org SL_SQUARES * $800
        rorg $F000
        include "squares.inc"

        org SL_DATA * $800
        rorg $F000
        include "help.inc"

        org SL_CHART * $800
        rorg $F000
        include "chart.inc"
        ECHO "slice 3, the room:", [$F800 - *]d, "bytes free"

        org SL_CKA * $800
        rorg $F000
        include "ck_image.inc"

        org SL_CKB * $800
        rorg $F000
        ds $200, 0
        include "ck_sym_b.inc"

        org 6 * $800
        rorg $F000
        ds (SLICES - 7) * $800, $FF

        include "kit_fixed.inc"
