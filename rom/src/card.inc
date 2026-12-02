; The card room: an event card, or how the game ended (spec, "The event
; card" and "Endings"; decisions 28). Many Worlds' card screen: four gauge
; bands, a picture of 96 by 25, three lines of words and two answers. An
; ending has its five lines where the words and answers go.
;
;   rows  0-23   the bands: FUEL, HULL, HOLD as bars of 2 points a cell,
;                CASH and OWE as sums; each with its crew member's trust
;   rows 24-48   the picture (tools/pics.py)
;   rows 50-66   the words; an ending's first line is the cartridge's own
;   rows 68, 74  the answers: "< LEFT" and "> RIGHT"; an ending's last line
;                is the game's seed and level (decisions 19)
;
; The stick chooses an answer, left or right; the bands its answer would
; move brighten, as in Many Worlds. Fire gives it: its effects, then the
; endings, then the card it leads to, or back to the chart, or into the
; port if the ship just docked. On an ending, fire goes to the title.
;
; Every zone is black while the card is drawn, so it appears whole. The
; picture's colours come last: GmLine1, for an ending's first line, writes
; buf, which lies over the zones' colours here.

C_SETUP         = 0
C_TEXT          = 1             ; 1-18: the nine lines, half a line each
C_PIC           = 19            ; 19-30: the picture's twelve columns
C_COLS          = 31            ; its colours, then the rest
C_DONE          = 32            ; drawn: waiting for an answer
C_ANSWER        = 33            ; fire: the answer to give
C_FIND          = 34            ; which ending: one tried a unit
REC_WORDS       = 1             ; in a card's record (tools/deck.py)
REC_EFFECTS     = 121
EFF_LEN         = 11
END_WORDS       = 3             ; in an ending's

BAND_FUEL       = $2A           ; the bands' colours
BAND_HULL       = $0C
BAND_HOLD       = $AA
BAND_CASH       = $1C
BAND_GONE       = $04           ; a crew member who has left
WORDS_COL       = $0E
END_COL         = $1E           ; an ending's own line
ANS_COL         = $0A           ; an answer, none chosen yet
ANS_ON          = $1E           ; the chosen one
ANS_OFF         = $04           ; the other
SEED_COL        = $08           ; an ending's last line: the seed and level

        SUBROUTINE
CardInit
        lda picture             ; the chart forces flicker: the player's choice back
        sta flicker
        lda #C_SETUP
        sta cstep
        rts

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
CardWork
        tax
        bne .units
        ldy #$FF                ; the sound: a frame of it
        jsr Snd
        lda cstep
        cmp #C_DONE
        bne .units
        jsr CdInput
.units  lda cstep
        cmp #C_FIND
        beq .find
        cmp #C_DONE
        beq .out
        bcs .ans
        cmp #C_COLS
        beq .cols
        bcs .out
        cmp #C_PIC
        bcs .pic
        cmp #C_SETUP
        beq .set
        TIME_LEFT TEXT_TICKS+14 ; half a line, built
        bcc .out
        jsr CdHalf
        jmp .units
.find   TIME_LEFT 10
        bcc .out
        jsr CdFind
        jmp .units
.set    TIME_LEFT 30
        bcc .out
        jsr CdSetup
        jmp .units
.pic    TIME_LEFT 28            ; a column: as the title's
        bcc .out
        jsr CdColumn
        jmp .units
.cols   TIME_LEFT 34
        bcc .out
        jsr CdPicCols
        jsr CdLight
        jmp .units
.ans    TIME_LEFT 40
        bcc .out
        jsr CdAnswer
.out    rts

; ------------------------------------------------------------------ set up
; CdSetup: every zone black; the cards' state from the ledger; which card,
; or which ending, and its picture.
        SUBROUTINE
CdSetup ldx #N_ZONES-1
        lda #0
.z      sta zc,x
        dex
        bpl .z
        lda #$FF
        sta csel
        lda #L_EV               ; flags, trust, gone
        ldx #cfl
        ldy #3
        jsr CdLoad
        ldy #SND_CARD           ; or the ending's win or loss
        jsr Snd
        lda over
        bne .end
        lda #L_EV+L_EVCARD      ; the card the draw chose
        ldx #ccard
        ldy #1
        jsr CdLoad
        jsr CdRecord
        lda #0                  ; its picture
        ldx #1
        jsr CdGetAt
        lda cbuf
        jmp .x
.end    lda #$80                ; an ending: CdFind finds which
        sta ccard
        lda #C_FIND
        sta cstep
        rts
.x      sta cpic
        inc cstep
        rts

; CdFind: is ending ccard - $80 the one, the first for the reason whose
; flags are set? If so, its picture and on; if not, the next.
        SUBROUTINE
CdFind  jsr CdRecord
        lda #0
        ldx #3                  ; reason, flags needed, picture
        jsr CdGetAt
        lda cbuf
        cmp over
        bne .no
        lda cbuf+1
        and cfl
        cmp cbuf+1
        bne .no
        lda cbuf+2              ; one that needs word that Sable has paid
        bpl .yes
        lda #L_EV+L_EVHEARD
        ldx #cbuf+3
        ldy #1
        jsr CdLoad
        lda cbuf+3
        beq .no
.yes    lda cbuf+2
        and #$7F
        sta cpic
        lda #C_TEXT
        sta cstep
        rts
.no     inc ccard
        lda ccard
        cmp #$80+N_ENDINGS
        bne .x
        dec ccard               ; never: the deck has one for every reason
        bne .yes
.x      rts

; CdLoad: A = an offset in the ledger, X = where in zero page, Y = how many.
        SUBROUTINE
CdLoad  sta ckcsrc
        stx ckcdst
        sty ckcn
        lda #>$F000
        sta ckcsrc+1
        lda #0
        sta ckcdst+1
        lda #LEDGER
        sta ckcb
        jmp RamLoad

; CdRecord: ckcs and ckcsrc: the card's record, or the ending's.
        SUBROUTINE
CdRecord
        lda ccard
        bmi .end
        ldx #0
        beq CdAt
.end    and #$7F
        ldx #1
        ; fall through

; CdAt: A = which, X = 0 a card, 1 an ending, 2 a picture: its slice in
; ckcs and its record's address in ckcsrc.
CdAt    ldy CdSl,x
        sty ckcs
.s      cmp CdPer,x             ; which slice
        bcc .in
        sbc CdPer,x
        inc ckcs
        bcs .s
.in     tay
        lda #<($F000+CD_STUB)
        sta ckcsrc
        lda #>($F000+CD_STUB)
        sta ckcsrc+1
.r      dey                     ; and where in it
        bmi .x
        lda ckcsrc
        clc
        adc CdRecLo,x
        sta ckcsrc
        lda ckcsrc+1
        adc CdRecHi,x
        sta ckcsrc+1
        jmp .r
.x      rts

CdSl    .byte SL_CARDS, SL_ENDS, SL_PICS
CdPer   .byte CARDS_PER, 255, PICS_PER
CdRecLo .byte <CARD_REC, <END_REC, <PIC_REC
CdRecHi .byte >CARD_REC, >END_REC, >PIC_REC

; CdGetAt: A = an offset (0-255) into the record at ckcsrc in slice ckcs,
; X = how many bytes (1-12): into cbuf, by the CdGet every data slice
; starts with.
        SUBROUTINE
CdGetAt clc
        adc ckcsrc
        sta ckcsrc
        bcc .n
        inc ckcsrc+1
.n      stx ckcn
        lda #cbuf
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #<$F000
        sta fvec
        lda #>$F000
        sta fvec+1
        lda ckcs
        jmp FarCall

; ------------------------------------------------------------------ the picture
; CdColumn: column cstep - C_PIC of the picture, its 25 rows into rows 24-48.
        SUBROUTINE
CdColumn
        lda cpic
        ldx #2
        jsr CdAt
        lda cstep
        sec
        sbc #C_PIC
        tax
        tay
.c      dey                     ; 25 bytes a column
        bmi .d
        lda ckcsrc
        clc
        adc #25
        sta ckcsrc
        bcc .c
        inc ckcsrc+1
        bcs .c
.d      lda ColWLo,x            ; row 48 is byte 79 - 48 of the column
        clc
        adc #79-48
        sta ckcdst
        lda ColWHi,x
        adc #0
        sta ckcdst+1
        lda #RAM_PIC
        sta ckcb
        lda #25
        sta ckcn
        jsr CkCopy
        inc cstep
        rts

; CdPicCols: the picture's six colours, after its columns (byte 300 on).
        SUBROUTINE
CdPicCols
        lda cpic
        ldx #2
        jsr CdAt
        inc ckcsrc+1
        lda #12*25-256
        ldx #6
        jsr CdGetAt
        ldx #5
.c      stx r0
        lda cbuf,x
        pha
        txa
        clc
        adc #ZG_PIC0
        tax
        pla
        jsr CdGroup
        ldx r0
        dex
        bpl .c
        inc cstep
        rts

; CdGroup: X = a group of zones (tools/zones.py), A = its colour.
        SUBROUTINE
CdGroup sta t0
        lda ZGroupLo,x
        sta tptr
        lda ZGroupHi,x
        sta tptr+1
        ldy #0
.l      lda (tptr),y
        bmi .x
        tax
        lda t0
        sta zc,x
        iny
        bne .l
.x      rts

; ------------------------------------------------------------------ the words
; CdHalf: half line cstep - C_TEXT: lines 0-3 the bands, 4-8 the words
; and answers, or an ending's five lines.
        SUBROUTINE
CdHalf  jsr CdWhich
        cmp #4
        bcs .w
        jsr CdBand
        jmp .draw
.w      ldx ccard
        bmi .end
        sec                     ; a card: 1 + (line - 4) * 24 + half * 12
        sbc #4
        jsr CdTimes24
        adc #REC_WORDS
        jmp .rec
.end    cmp #4
        beq .l1
        cmp #8
        bne .el
        FAR GmSeed, SL_WORDS    ; the last line: the game's seed and level
        jmp .cpy
.l1     FAR GmLine1, SL_WORDS   ; the ending's own line, into buf
.cpy    jsr CdWhich             ; (they may use r1 and r2)
        lda r2
        beq .h
        lda #12
.h      tax
        ldy #0
.cp     lda buf,x
        sta cbuf,y
        inx
        iny
        cpy #12
        bne .cp
        beq .draw
.el     sec                     ; an ending: 3 + (line - 5) * 24 + half * 12
        sbc #5
        jsr CdTimes24
        adc #END_WORDS
.rec    sta r0
        jsr CdRecord
        lda r0
        ldx #12
        jsr CdGetAt
.draw   lda #cbuf
        sta tptr
        lda #0
        sta tptr+1
        ldx r1
        lda CdRows,x
        sta trow
        lda r2
        beq .c
        lda #12
.c      sta tcol
        lda #12
        sta tlen
        jsr DrawStr
        inc cstep
        rts

; CdWhich: the half line cstep is on: the line in r1 (and A), the half in r2.
        SUBROUTINE
CdWhich lda cstep
        sec
        sbc #C_TEXT
        lsr
        sta r1
        lda #0
        rol
        sta r2
        lda r1
        rts

; CdTimes24: A = a line: A * 24 + r2 * 12, carry clear.
        SUBROUTINE
CdTimes24
        asl
        asl
        asl
        sta t0                  ; * 8
        asl
        adc t0                  ; * 24
        ldx r2
        beq .x
        adc #12
.x      clc
        rts

CdRows  .byte 0, 6, 12, 18, 50, 56, 62, 68, 74

; CdBand: band r1, half r2, into cbuf. FUEL, HULL and HOLD: the name, a
; bar of ten cells, 2 points a cell, to 20, on a dotted track as far as the
; gauge goes; the number; the crew member's trust. CASH: credit and owed.
;
;   FUEL [[[[[[\]]]   13  ^^@        CASH  $1240  OWE 1250 ^^^
        SUBROUTINE
CdBand  ldx #11
        lda #" "
.b      sta cbuf,x
        dex
        bpl .b
        lda r1
        cmp #3
        bne .gauge
        jmp CdCash
.gauge  jsr CdGauge             ; r0 = the value, t0 = the gauge's top
        lda r2
        bne .right
        lda r1                  ; the name
        asl
        asl
        tay
        ldx #0
.n      lda CdName,y
        sta cbuf,x
        iny
        inx
        cpx #4
        bne .n
        ldy #0                  ; cells 0-6 at 5-11
        ldx #5
        jmp CdCells
.right  ldy #7                  ; cells 7-9 at 0-2
        ldx #0
        lda #10
        jsr CdCells2
        lda r0                  ; the number at 4-6
        sta pSL
        lda #0
        sta pSL+1
        jsr CdDigits
        lda pDL+1
        sta cbuf+4
        lda pDL+2
        sta cbuf+5
        lda pDL+3
        sta cbuf+6
        ldx #9
        jmp CdPips

; CdCells: cells Y to 6 of the bar from cbuf,X. CdCells2: to cell A - 1.
        SUBROUTINE
CdCells lda #7
CdCells2
        sta t1
.c      tya                     ; points left in the cell: value - 2 * cell
        asl
        sta mw
        lda r0
        sec
        sbc mw
        bcc .empty
        beq .empty
        cmp #1
        beq .half
        lda #"["
        bne .s
.half   lda #"\"
        bne .s
.empty  lda mw                  ; the track, as far as the gauge goes
        cmp t0
        lda #"]"
        bcc .s
        lda #" "
.s      sta cbuf,x
        inx
        iny
        cpy t1
        bne .c
        rts

; CdGauge: band r1's value in r0 (most 20 on the bar), its top in t0.
        SUBROUTINE
CdGauge lda r1
        bne .h
        lda fuel
        sta r0
        lda #FUEL_MAX           ; the bigger tank: 30
        ldx upg
        cpx #2
        bcc .t
        lda #FUEL_MAX+TANK_UP
        bne .t
.h      cmp #1
        bne .hold
        lda hull
        sta r0
        lda #HULL_MAX
        bne .t
.hold   lda goods
        clc
        adc goods+1
        adc goods+2
        adc cargo
        sta r0
        lda upg
        lsr
        lda #HOLD_MAX
        bcc .t
        lda #HOLD_MAX+HOLD_UP
.t      sta t0
        rts

; CdPips: crew member r1's trust at cbuf,X: a pip each, filled or not, or
; OUT if they have gone.
        SUBROUTINE
CdPips  ldy r1
        lda cgo
        and CdBit,y
        beq .here
        lda #"O"
        sta cbuf,x
        lda #"U"
        sta cbuf+1,x
        lda #"T"
        sta cbuf+2,x
        rts
.here   lda ctr                 ; (ctr >> 2 * r1) & 3
        dey
        bmi .t
.sh     lsr
        lsr
        dey
        bpl .sh
.t      and #3
        sta t0
        ldy #0
.p      lda #"^"
        cpy t0
        bcc .s
        lda #"@"
.s      sta cbuf,x
        inx
        iny
        cpy #3
        bne .p
        rts

; CdCash: "CASH  $1240" then "OWE 1250 ^^^".
        SUBROUTINE
CdCash  lda r2
        bne .owe
        ldx #3
.n      lda CdName+12,x
        sta cbuf,x
        dex
        bpl .n
        lda credit
        sta pSL
        lda credit+1
        sta pSL+1
        jsr CdDigits
        ldx #3                  ; digits at 7-10, a $ before the first
.d      lda pDL,x
        sta cbuf+7,x
        dex
        bpl .d
        ldx #7
.f      lda cbuf,x
        cmp #" "
        bne .dol
        inx
        bne .f
.dol    lda #"$"
        sta cbuf-1,x
        rts
.owe    ldx #2
.o      lda CdOwe,x
        sta cbuf,x
        dex
        bpl .o
        lda owed
        sta pSL
        lda owed+1
        sta pSL+1
        jsr CdDigits
        ldx #3
.e      lda pDL,x
        sta cbuf+4,x
        dex
        bpl .e
        ldx #9
        jmp CdPips

CdName  .byte "FUELHULLHOLDCASH"
CdOwe   .byte "OWE"
CdBit   .byte 1, 2, 4, 8

; CdDigits: pSL (0-9999) as four characters at pDL to pDH+1, the leading
; zeros as spaces. pSL is used up.
        SUBROUTINE
CdDigits
        ldx #0
.p      ldy #"0"
.s      lda pSL
        sec
        sbc CdPowLo,x
        sta t0
        lda pSL+1
        sbc CdPowHi,x
        bcc .d
        sta pSL+1
        lda t0
        sta pSL
        iny
        bne .s
.d      tya
        sta pDL,x
        inx
        cpx #4
        bne .p
        ldx #0
.b      lda pDL,x
        cmp #"0"
        bne .x
        lda #" "
        sta pDL,x
        inx
        cpx #3
        bne .b
.x      rts

CdPowLo .byte <1000, <100, <10, <1
CdPowHi .byte >1000, >100, >10, >1

; ------------------------------------------------------------------ colours
; CdLight: every zone's colour but the picture's. The bands the chosen
; answer would move are brighter; a crew member who has gone is dim.
        SUBROUTINE
CdLight lda #0
        sta r2                  ; the bands the answer moves
        lda csel
        bmi .bands
        jsr CdEffects
        ldy #0
.e      lda cbuf,y
        cmp #$FF
        beq .bands
        tax
        lda CdOpBand,x
        bpl .m
        cpx #E_LEAVE
        bne .ne
        lda cbuf+1,y            ; who leaves
.m      tax
        lda CdBit,x
        ora r2
        sta r2
.ne     iny
        iny
        bne .e
.bands  ldx #3
.b      stx r1
        lda cgo
        and CdBit,x
        beq .here
        lda #BAND_GONE
        bne .s
.here   lda CdBandCol,x
        tay
        lda r2
        and CdBit,x
        beq .y
        iny                     ; brighter
        iny
.y      tya
.s      jsr CdGroup
        ldx r1
        dex
        bpl .b
        lda #WORDS_COL
        ldx #ZG_WORDS2
        jsr CdGroup
        ldx ccard
        bpl .card
        lda #END_COL            ; an ending: its own line gold, the rest white
        ldx #ZG_WORDS
        jsr CdGroup
        lda #WORDS_COL
        ldx #ZG_LEFT
        jsr CdGroup
        lda #SEED_COL
        ldx #ZG_RIGHT
        jmp CdGroup
.card   lda #WORDS_COL
        ldx #ZG_WORDS
        jsr CdGroup
        lda csel
        bpl .ch
        lda #ANS_COL
        ldx #ZG_LEFT
        jsr CdGroup
        lda #ANS_COL
        ldx #ZG_RIGHT
        jmp CdGroup
.ch     lda #ANS_OFF            ; the chosen gold, the other dim
        ldx csel
        beq .l
        lda #ANS_ON
.l      ldx #ZG_RIGHT
        jsr CdGroup
        lda #ANS_ON
        ldx csel
        beq .l2
        lda #ANS_OFF
.l2     ldx #ZG_LEFT
        jmp CdGroup

CdBandCol .byte BAND_FUEL, BAND_HULL, BAND_HOLD, BAND_CASH
; Which band an effect moves, by its op; $FF: none, or (E_LEAVE) its argument.
CdOpBand  .byte 0, 1, 3, 3, 2, 2, 2, 0, 1, 2, 3, $FF, $FF, $FF, $FF, $FF, $FF

; CdEffects: the chosen answer's effects, into cbuf.
        SUBROUTINE
CdEffects
        jsr CdRecord
        lda #REC_EFFECTS
        ldx csel
        beq .l
        lda #REC_EFFECTS+EFF_LEN
.l      ldx #EFF_LEN
        jmp CdGetAt

; ------------------------------------------------------------------ input
        SUBROUTINE
CdInput lda btnNew
        lsr                     ; RESET: back to the title
        bcc .r
        lda #0
        sta nextroom
        rts
.r      lda ccard
        bpl .card
        lda btnNew              ; an ending: fire for the title
        bpl .x
        lda #0
        sta nextroom
.x      rts
.card   lda joyNew
        and #$C0                ; left (bit 6) or right (bit 7): choose
        beq .f
        ldx #0
        asl
        bcc .s
        inx
.s      stx csel
        jsr CdLight
.f      lda btnNew
        bpl .x
        lda csel
        bmi .x                  ; nothing chosen yet
        lda #C_ANSWER
        sta cstep
        rts

; ------------------------------------------------------------------ the answer
; CdAnswer: the chosen answer's effects, in order (model/events.py, apply);
; then an ending, if the game ends; else the card it leads to, or out.
        SUBROUTINE
CdAnswer
        jsr CdEffects
        lda #$FF
        sta r1                  ; the card it leads to
        ldy #0
.e      lda cbuf,y
        cmp #$FF
        beq .done
        sta r0
        lda cbuf+1,y
        sta r2
        sty mb
        jsr CdEffect
        ldy mb
        iny
        iny
        bne .e
.done   lda #cfl                ; the cards' state back into the ledger
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+L_EV)
        sta ckcdst
        lda #>($F400+L_EV)
        sta ckcdst+1
        lda #LEDGER
        sta ckcb
        lda #3
        sta ckcn
        jsr CkCopy
        lda over                ; an ending, from the answer or the rules
        bne .ending
        FAR EvEnds, SL_EVENTS
        txa
        beq .on
        stx over
.ending lda docked
        and #1
        sta docked
        lda #C_SETUP
        sta cstep
        rts
.on     lda r1
        bmi .out
        jsr CdShow              ; the card it leads to
        lda #C_SETUP
        sta cstep
        rts
.out    lda #ROOM_CHART
        ldx docked              ; into the port if the ship just docked
        bpl .go
        lda docked
        and #1
        sta docked
        lda #ROOM_PORT
.go     sta nextroom
        lda #C_DONE
        sta cstep
        rts

; CdShow: card r1 is shown: its bit, and it is the card (in the ledger).
        SUBROUTINE
CdShow  lda #L_EV+3
        ldx #cbuf
        ldy #SHOWN_BYTES
        jsr CdLoad
        lda r1
        lsr
        lsr
        lsr
        tay
        lda r1
        and #7
        tax
        lda cbuf,y
        ora CdBit8,x
        sta cbuf,y
        lda r1
        sta cbuf+SHOWN_BYTES
        lda #cbuf
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+L_EV+3)
        sta ckcdst
        lda #>($F400+L_EV+3)
        sta ckcdst+1
        lda #LEDGER
        sta ckcb
        lda #SHOWN_BYTES+1      ; the shown bits and the card byte after them
        sta ckcn
        jmp CkCopy

CdBit8  .byte 1, 2, 4, 8, 16, 32, 64, 128

; CdEffect: op r0, argument r2 (signed).
        SUBROUTINE
CdEffect
        lda r0
        cmp #E_CREDIT
        bcs .money
        tax                     ; fuel (0) or hull (1): fuel and hull lie together
        lda fuel,x
        clc
        adc r2
        bpl .top
        lda #0
.top    sta t0
        lda CdTop,x             ; the most: the hull's, or the tank's
        cpx #0
        bne .c
        ldy upg
        cpy #2
        bcc .c
        lda #FUEL_MAX+TANK_UP
.c      cmp t0
        bcc .s
        lda t0
.s      sta fuel,x
        rts
.money  cmp #E_GOOD
        bcs .goods
        sbc #E_CREDIT-1         ; carry clear: 0 credit, 1 owed
        asl
        tax                     ; credit,x: credit or owed
        jmp CdMoney
.goods  cmp #E_TRUST
        bcs .trust
        sbc #E_GOOD-1           ; carry clear
        tax
        lda r2
        bmi .less
        jsr CdRoom              ; adding: as much as there is room for
        cmp r2
        bcc .add
        lda r2
.add    clc
        adc goods,x
        sta goods,x
        rts
.less   clc
        adc goods,x
        bcs .g
        lda #0
.g      sta goods,x
        rts
.trust  cmp #E_LEAVE
        bcs .other
        sbc #E_TRUST-1          ; carry clear: the crew member
        jmp CdTrust
.other  bne .set
        ldx r2                  ; E_LEAVE
        lda CdBit,x
        ora cgo
        sta cgo
        rts
.set    cmp #E_SET
        bne .clr
        lda cfl
        ora r2
        sta cfl
        rts
.clr    cmp #E_CLEAR
        bne .light
        lda r2
        eor #$FF
        and cfl
        sta cfl
        rts
.light  cmp #E_LIGHT
        bne .next
        ldx #N_LAMPS-1
.lp     lda CdLampSec,x
        cmp ship
        bne .nl
        lda CdBit,x
        ora lamps
        sta lamps
.nl     dex
        bpl .lp
        rts
.next   cmp #E_NEXT
        bne .end
        lda r2
        sta r1
        rts
.end    lda r2                  ; E_END
        sta over
        rts

CdTop   .byte FUEL_MAX, HULL_MAX
CdLampSec .byte LAMP_SEC0, LAMP_SEC1, LAMP_SEC2, LAMP_SEC3

; CdRoom: A = room in the hold. Keeps X.
        SUBROUTINE
CdRoom  lda upg
        lsr
        lda #HOLD_MAX
        bcc .s
        lda #HOLD_MAX+HOLD_UP
.s      sec
        sbc goods
        sbc goods+1
        sbc goods+2
        sbc cargo
        rts

; CdMoney: credit,x (X = 0) or owed (X = 2) moves by r2 tens: credit stops
; at 0 and 9,999, owed at 0.
        SUBROUTINE
CdMoney lda r2                  ; |r2| * 10 into pSL
        bpl .p
        eor #$FF
        clc
        adc #1
.p      sta pSL
        lda #0
        sta pSL+1
        asl pSL                 ; * 2
        rol pSL+1
        lda pSL
        sta t0
        lda pSL+1
        sta mw
        asl pSL                 ; * 8
        rol pSL+1
        asl pSL
        rol pSL+1
        lda pSL                 ; * 10
        clc
        adc t0
        sta pSL
        lda pSL+1
        adc mw
        sta pSL+1
        lda r2
        bmi .sub
        lda credit,x
        clc
        adc pSL
        sta credit,x
        lda credit+1,x
        adc pSL+1
        sta credit+1,x
        cpx #0
        bne .x
        lda credit+1            ; credit stops at CREDIT_MAX
        cmp #>CREDIT_MAX
        bcc .x
        bne .cap
        lda credit
        cmp #<CREDIT_MAX+1
        bcc .x
.cap    lda #<CREDIT_MAX
        sta credit
        lda #>CREDIT_MAX
        sta credit+1
.x      rts
.sub    lda credit,x
        sec
        sbc pSL
        sta t0
        lda credit+1,x
        sbc pSL+1
        bcc .zero
        sta credit+1,x
        lda t0
        sta credit,x
        rts
.zero   lda #0
        sta credit,x
        sta credit+1,x
        rts

; CdTrust: A = a crew member: their trust moves by r2, from 0 to 3.
        SUBROUTINE
CdTrust asl
        tay                     ; the field's shift, 2 * crew member
        sty t0
        lda ctr
.d      dey
        bmi .g
        lsr
        jmp .d
.g      and #3
        clc
        adc r2
        bpl .lo
        lda #0
.lo     cmp #4
        bcc .ok
        lda #3
.ok     ldy t0                  ; back into its two bits
.u      dey
        bmi .put
        asl
        jmp .u
.put    sta mw
        ldy t0
        lda #3
.m      dey
        bmi .mk
        asl
        jmp .m
.mk     eor #$FF
        and ctr
        ora mw
        sta ctr
        rts

        include "card_zone.inc"
