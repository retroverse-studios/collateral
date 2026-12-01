; Test ROM 2 of the spec's M0: can the chart give every sector its own
; colour? A lab kit cartridge with one room. The room copies a kernel into
; two RAM banks and runs it from there; see ck_image.inc.

        processor 6502

SLICES          = 16
SL_MENU         = 0
SL_SQUARES      = 1
SL_DATA         = 2
SL_CHART        = 3             ; the room's code
SL_CKA          = 4             ; the RAM image: kernel code, then map rows 1-4
SL_CKB          = 5             ; map rows 5-8, at the same place in the image

; Both of the kit's pictures, chosen on the menu: scanlines (at power on),
; or flicker. The chart's own kernel always flickers; see chart.inc.
KIT_DISPLAY_SWITCH = 1

        include "kit_defs.inc"

NITEMS          = 2
ROOM_CHART      = 1
ROOM_PICTURE    = 2             ; not a room: it switches the picture and goes back
ITEM_PICTURE    = 1
BANK_A          = 1             ; RAM banks: 0 is the kit's picture
BANK_B          = 2

        org ROOMZP
picture ds 1                    ; bit 0: the player's choice, 1 flicker. Bit 7:
                                ; just switched, so the menu shows that item
ROOMZP2
        org ROOMZP2
        include "kit_menu_zp.inc"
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
        include "kit_menu.inc"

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
