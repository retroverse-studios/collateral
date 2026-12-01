; Collateral, the game cartridge. A lab kit cartridge of 128K, 3E, with
; two rooms so far: the title (room 0, in place of the kit's menu) and the
; chart, where the game is played. The rules are the Python model's
; (../model/), and tests/ drives this ROM beside it.

        processor 6502

SLICES          = 64            ; 128K
SL_MENU         = 0             ; the title, room 0
SL_SQUARES      = 1             ; unused: the kit's multiply is left out
SL_DATA         = 2
SL_CHART        = 3             ; the chart room's code
SL_CKA          = 4             ; the chart kernel's RAM image
SL_GAME         = 5             ; the game's rules and words, reached by FarCall

; The table of rooms is in the title's slice, to spare the fixed slice.
ROOMTAB_SLICE   = SL_MENU

; Both of the kit's pictures, chosen on the title: scanlines (at power on),
; or flicker. The chart's own kernel always flickers its symbols.
KIT_DISPLAY_SWITCH = 1
KIT_NO_MULTIPLY = 1
KIT_NO_CELLS    = 1
KIT_NO_MULSA    = 1

        include "kit_defs.inc"
        include "map_const.inc"

ROOM_CHART      = 1
BANK_A          = 1             ; RAM banks: 0 is the kit's picture
BANK_B          = 2

; ------------------------------------------------------------------ zero page
; The game: shared by every room, kept while the player moves between them.
        org ROOMZP
picture ds 1                    ; the player's choice: 0 scanlines, 1 flicker
level   ds 1                    ; 0 NORMAL (at power on), 1 HARD, 2 EASY
seed    ds 2                    ; the game's seed, from the title's count
rng     ds 2                    ; the seeded coin: model/rng.py
ship    ds 1                    ; the ship's sector, y * 8 + x
fuel    ds 1
hull    ds 1
credit  ds 2
owed    ds 2
turn    ds 1
lamps   ds 1                    ; bit i: lamp i is lit
wake    ds 1                    ; the Wake's sector
patrol  ds 1                    ; the patrol's sector
beati   ds 1                    ; the beat sector it heads for next
over    ds 1                    ; 0 playing; $FF: the title asks for a new game; else how it ended
fvec    ds 2                    ; FarCall: the routine
fsave   ds 1                    ; FarCall: the slice to go back to
ncoin   ds 1                    ; NewStep: 0 to start, then coins still to draw + 1
GAMEZP_END
        org GAMEZP_END
        include "title_zp.inc"
MENUZP_END
        org GAMEZP_END
        include "chart_zp.inc"
CHARTZP_END
    IF CHARTZP_END > MENUZP_END
ZPEND   = CHARTZP_END           ; for the tests: the deepest variables end here
    ELSE
ZPEND   = MENUZP_END
    ENDIF
        IF MENUZP_END > $F4 || CHARTZP_END > $F4
            ECHO "a room's variables run into the stack:", MENUZP_END, CHARTZP_END
            ERR
        ENDIF

        seg code

        org SL_MENU * $800
        rorg $F000
        include "title.inc"
        include "cart_rooms.inc"
        ECHO "slice 0, the title:", [$F800 - *]d, "bytes free"

        org SL_SQUARES * $800
        rorg $F000
        ds $800, $FF

        org SL_DATA * $800
        rorg $F000
        include "help.inc"

        org SL_CHART * $800
        rorg $F000
        include "chart.inc"
        ECHO "slice 3, the chart:", [$F800 - *]d, "bytes free"

        org SL_CKA * $800
        rorg $F000
        include "ck_image.inc"

        org SL_GAME * $800
        rorg $F000
        include "game_new.inc"
        include "text.inc"
        include "rules.inc"
        include "map_game.inc"
        ECHO "slice 5, the game:", [$F800 - *]d, "bytes free"

        org 6 * $800
        rorg $F000
        ds (SLICES - 7) * $800, $FF

        SUBROUTINE              ; the kit's local labels start a scope of their own
        include "kit_fixed.inc"
