; Collateral, the game cartridge. A lab kit cartridge of 128K, 3E, with
; four rooms: the title (room 0, in place of the kit's menu), the chart,
; where the game is played, the port, and the card (events and endings). The rules are the Python model's
; (../model/), and tests/ drives this ROM beside it.

        processor 6502

SLICES          = 64            ; 128K
SL_MENU         = 0             ; the title, room 0, and the table of rooms
SL_SQUARES      = 1             ; unused: the kit's multiply is left out
SL_DATA         = 2
SL_CHART        = 3             ; the chart room
SL_CKA          = 4             ; the chart kernel's RAM image
SL_RULES        = 5             ; the coin, a new game, the world's turn: by FarCall
SL_WORDS        = 6             ; the words of every screen: by FarCall
SL_PORT         = 7             ; the port room
SL_NEWS         = 8             ; the news: by FarCall
SL_CARD         = 9             ; the card room: events and endings
SL_EVENTS       = 10            ; how a turn ends, and the draw: by FarCall
SL_CARDS        = 11            ; the cards' words and effects (tools/deck.py)
SL_ENDS         = SL_CARDS + CARD_SLICES   ; the endings
SL_PICS         = SL_ENDS + 1   ; the pictures (tools/pics.py)
SL_LOG          = SL_PICS + 2   ; the ship's log: by FarCall
SL_SABLE        = SL_LOG + 1    ; Sable's turn: by FarCall
SL_SABLE2       = SL_SABLE + 1  ; and its second half
SL_SYMS         = SL_SABLE2 + 1 ; the chart's symbols: by FarCall
SL_SOUND        = SL_SYMS + 1   ; sound: by FarCall
SL_EFFECT       = SL_SOUND + 1  ; an answer's effects: by FarCall
SL_AUTO         = SL_EFFECT + 1 ; multi-sector course plotting: by FarCall
TS_LAMP         = 70            ; tstage 70-85: the delay map again, after a lamp is lit
SNDB            = 7             ; RAM bank: the sound's state (with Sable's prices)
SND_POS         = $40           ; 2: the next note, and this one's frames left
AUTO_POS        = $42           ; 2: autopilot dest ($FF none) and frame wait
AUTO_DELAY      = 16            ; frames between autopilot hops (~0.27s)

ROOMTAB_SLICE   = SL_MENU       ; the table of rooms, out of the fixed slice

; Both of the kit's pictures, chosen on the title: scanlines (at power on),
; or flicker. The chart's own kernel always flickers its symbols.
KIT_DISPLAY_SWITCH = 1
KIT_NO_MULTIPLY = 1
KIT_NO_CELLS    = 1
KIT_NO_MULSA    = 1
KIT_KEEP_SELECT = 1             ; SELECT steps the chart's overlays, not back to the title

        include "kit_defs.inc"
        include "map_const.inc"
        include "deck_const.inc"

ROOM_CHART      = 1
ROOM_PORT       = 2
ROOM_CARD       = 3
BANK_A          = 1             ; RAM banks: 0 is the kit's picture,
BANK_B          = 2             ; 1 and 2 the chart's kernel,
LEDGER          = 3             ; 3 the world's state (below),
HIST            = 4             ; 4 the last 16 turns of it,
NEWSB           = 5             ; 5 what the ship knows now (below)

; The history, RAM bank 4: slot t & 15 holds the ledger's first 42 bytes
; as they were at the end of turn t, at t * 64. A new game fills all 16.
HIST_LEN        = 44
; RAM bank 5: what the ship knows from where it is.
N_DELAY         = $00           ; 64: each sector's delay, the model's delay(s)
N_PRING         = $40           ; 16: the patrol's sector at the end of turn t, at t & 15
N_WRING         = $50           ; 16: the Wake's, the same way
N_MKT           = $60           ; 9: each port's price, as known, of the good the market overlay is for
N_WAKEK         = $69           ; 1: how old the Wake's report is
N_SRING         = $70           ; 16: Sable's sector at the end of turn t, at t & 15
N_SABLEK        = $6A           ; 1: how old Sable's report is
NW_REPORTS      = 13            ; nwork's start after a turn: the reports, then the overlay
NW_OVERLAY      = 10            ; and after SELECT: the overlay alone

; The ledger, RAM bank 3: offsets from $F000 (read) and $F400 (write).
; $00-$29 is what the history keeps of a turn, in one piece.
L_OFFS          = $00           ; 27: each price's drift, port * 3 + good, signed
L_SHORT         = $1B           ; 9: each port's shortage: good * 64 + extra, or 0
L_PATROL        = $24           ; 5: the patrol's sector, beat place, beat way (1 or -1), chase, cool
L_WAKE          = $29           ; 1: the Wake's sector
L_SBSEC         = $2A           ; 2: Sable's sector, and 1 while Sable still owes (M6)
L_JOBS          = $30           ; 9 * 5: each port's board: dest ($FF none), units, pay (2), due
L_CARGO         = $60           ; 4 * 5: the jobs aboard, the same way
L_EV            = $74           ; the cards (decisions 28): the story flags, the crew's
                                ; trust (2 bits each), who has gone, the cards shown
                                ; (SHOWN_BYTES, bit i card i), then the card to show
L_EVCARD        = 3 + SHOWN_BYTES
L_EVHEARD       = L_EVCARD + 1  ; 1 once word has come that Sable has paid in full
L_EVFLAGS2      = L_EVHEARD + 1 ; the story flags 8-15: what the world remembers (decisions 30)
L_RELAMP        = L_EVFLAGS2 + 1; TS_LAMP once a card has lit a lamp, for the chart; else 0
L_SABLE         = $80           ; 16: Sable's ship, as the game's ship fields lie (ship to
                                ; owed, docked to upg: sable.inc swaps them), its goal, why
L_SCARGO        = $90           ; 4 * 5: Sable's jobs aboard
JOB_SIZE        = 5
MAX_CARGO       = 4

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
over    ds 1                    ; 0 playing; $FF: the title asks for a new game; else END_
docked  ds 1                    ; 1 while docked
dturn   ds 1                    ; the turn the ship docked
goods   ds 3                    ; units of each good aboard
cargo   ds 1                    ; units of the jobs aboard
upg     ds 1                    ; bit 0 the bigger hold, bit 1 the bigger tank
ovl     ds 1                    ; the chart's overlay: 0 danger, 1 news age, 2 market, 3 lamps
fvec    ds 2                    ; FarCall: the routine
fsave   ds 1                    ; FarCall: the slice to go back to
; for CkCopy and RamLoad in the fixed slice, which every room uses
ckcs    ds 1                    ; the slice to copy from
ckcb    ds 1                    ; the RAM bank to copy to, or from
ckcsrc  ds 2
ckcdst  ds 2
ckcn    ds 1                    ; how many bytes
GAMEZP_END
; A work buffer for the chart and the port: a line of text, a pair of
; sectors, or a piece of the ledger. Each use finishes in its unit, except a
; line of text, which keeps it until both halves are drawn.
buf     ds 24
BUFZP_END
        org GAMEZP_END          ; the title needs no buf
        include "title_zp.inc"
MENUZP_END
        org BUFZP_END
        include "chart_zp.inc"
CHARTZP_END
        org BUFZP_END
        include "port_zp.inc"
PORTZP_END
        org GAMEZP_END          ; the card's zones lie where the title's do
        include "card_zp.inc"
CARDZP_END
        IF MENUZP_END > $F4 || CHARTZP_END > $F4 || PORTZP_END > $F4 || CARDZP_END > $F4
            ECHO "a room's variables run into the stack:", MENUZP_END, CHARTZP_END, PORTZP_END, CARDZP_END
            ERR
        ENDIF
; For the tests: where the deepest room's variables end, which the stack
; must stay above.
ZPEND   SET CHARTZP_END
        IF MENUZP_END > ZPEND
ZPEND   SET MENUZP_END
        ENDIF
        IF PORTZP_END > ZPEND
ZPEND   SET PORTZP_END
        ENDIF
        IF CARDZP_END > ZPEND
ZPEND   SET CARDZP_END
        ENDIF
        ECHO "zero page left: title", [$F4 - MENUZP_END]d, "chart", [$F4 - CHARTZP_END]d, "port", [$F4 - PORTZP_END]d, "card", [$F4 - CARDZP_END]d

; FAR Label, Slice: jsr to Label in another slice, through the fixed slice.
        MAC FAR
        lda #<{1}
        sta fvec
        lda #>{1}
        sta fvec+1
        lda #{2}
        jsr FarCall
        ENDM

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

        org SL_RULES * $800
        rorg $F000
        include "map_rules.inc"         ; first: the coin's tables start the slice
        include "rules.inc"
        ECHO "slice 5, the rules:", [$F800 - *]d, "bytes free"

        org SL_WORDS * $800
        rorg $F000
        include "text.inc"
        include "map_words.inc"
        ECHO "slice 6, the words:", [$F800 - *]d, "bytes free"

        org SL_PORT * $800
        rorg $F000
        include "port.inc"
        ECHO "slice 7, the port:", [$F800 - *]d, "bytes free"

        org SL_NEWS * $800
        rorg $F000
        include "news.inc"
        include "map_news.inc"
        ECHO "slice 8, the news:", [$F800 - *]d, "bytes free"

        org SL_CARD * $800
        rorg $F000
        include "card.inc"
        ECHO "slice 9, the card:", [$F800 - *]d, "bytes free"

        org SL_EVENTS * $800
        rorg $F000
        include "deck_tables.inc"       ; first: the coin's tables start the slice
        include "events.inc"
        include "deck_events.inc"
        ECHO "slice 10, the events:", [$F800 - *]d, "bytes free"

        include "deck_cards.inc"        ; CARD_SLICES of them: SL_ENDS is after
        org SL_ENDS * $800
        rorg $F000
        include "deck_ends.inc"
        include "pics.inc"
        IF PIC_SLICES != 2
            ECHO "main.asm keeps two slices for the pictures, not", PIC_SLICES
            ERR
        ENDIF

        org SL_LOG * $800
        rorg $F000
        include "log.inc"
        ECHO "slice", [SL_LOG]d, "is the ship's log:", [$F800 - *]d, "bytes free"

        org SL_SABLE * $800
        rorg $F000
        include "sable.inc"
        ECHO "slice", [SL_SABLE]d, "is Sable:", [$F800 - *]d, "bytes free"

        org SL_SABLE2 * $800
        rorg $F000
        include "sable_act.inc"
        ECHO "slice", [SL_SABLE2]d, "is Sable acting:", [$F800 - *]d, "bytes free"

        org SL_SYMS * $800
        rorg $F000
        include "syms.inc"
        ECHO "slice", [SL_SYMS]d, "is the chart's symbols:", [$F800 - *]d, "bytes free"

        org SL_SOUND * $800
        rorg $F000
        include "sound.inc"
        ECHO "slice", [SL_SOUND]d, "is sound:", [$F800 - *]d, "bytes free"

        org SL_EFFECT * $800
        rorg $F000
SB_CREDIT       = credit - ship ; Sable's credit in L_SABLE, as the ship fields lie
        include "effects.inc"
        ECHO "slice", [SL_EFFECT]d, "is the effects:", [$F800 - *]d, "bytes free"

        org SL_AUTO * $800
        rorg $F000
        include "auto.inc"
        ECHO "slice", [SL_AUTO]d, "is autopilot:", [$F800 - *]d, "bytes free"

        org (SL_AUTO + 1) * $800
        rorg $F000
        ds (SLICES - 2 - SL_AUTO) * $800, $FF

        SUBROUTINE              ; the kit's local labels start a scope of their own
        include "kit_fixed.inc"
