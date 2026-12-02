; The news: the history of the last 16 turns, how old each
; sector's news is, and the reports of the patrol and the Wake. In its own
; slice, reached by FarCall from the chart. model/news.py is the reference.

; NLedLoad: as rules.inc's LedLoad, in this slice.
        SUBROUTINE
NLedLoad
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #buf
        sta ckcdst
        lda #0
        sta ckcdst+1
        stx ckcn
        lda #LEDGER
        sta ckcb
        jmp RamLoad

; SecDist: A, X = two sectors. Returns the sectors between them in A.
; Uses pSL, pSH.
        SUBROUTINE
SecDist sta pSL
        stx pSH
        and #7
        sta t0
        txa
        and #7
        sec
        sbc t0
        bcs .x
        eor #$FF
        adc #1
.x      sta t0
        lda pSL
        lsr
        lsr
        lsr
        sta pSL
        lda pSH
        lsr
        lsr
        lsr
        sec
        sbc pSL
        bcs .y
        eor #$FF
        adc #1
.y      clc
        adc t0
        rts

; ------------------------------------------------------------------ the history
; HistPart: X = a slot (0-15), A = 0 or 1: half of the ledger's first
; HIST_LEN bytes into that slot of the history. The second half also puts
; the patrol's and the Wake's sectors into their rings.
HALF            = HIST_LEN / 2
        SUBROUTINE
HistPart
        stx r0
        sta r1
        beq .a
        lda #HALF
.a      sta r2                  ; the half's first byte
        ldx #HALF
        jsr NLedLoad
        lda r0                  ; into slot * 64 + first
        lsr
        lsr
        sta ckcdst+1
        lda r0
        and #3
        lsr
        ror
        ror                     ; (slot & 3) * 64
        ora r2
        sta ckcdst
        lda ckcdst+1
        clc
        adc #>$F400
        sta ckcdst+1
        lda #HIST
        jsr .copy
        lda r1
        beq .x
        lda #N_PRING            ; the rings
        ldx #L_PATROL-HALF
        jsr .ring
        lda #N_WRING
        ldx #L_WAKE-HALF
        jsr .ring
        lda #N_SRING            ; Sable's
        ldx #L_SBSEC-HALF
.ring   clc
        adc r0
        sta ckcdst
        lda #>$F400
        sta ckcdst+1
        txa
        clc
        adc #buf
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #1
        sta ckcn
        lda #NEWSB
        sta ckcb
        lda #SL_NEWS
        sta ckcs
        jmp CkCopy
.copy   sta ckcb
        lda #buf
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #HALF
        sta ckcn
        lda #SL_NEWS
        sta ckcs
        jmp CkCopy
.x      rts

; NewHist: a new game's last stages, after rules.inc's NewStep.
;   nstep 32-63  slot (nstep-32)/2, half nstep&1: the dealt world
;   64-79        a half row of the delay map
; Then nstep is 0 and over is 0: the game is dealt.
        SUBROUTINE
NewHist lda nstep
        cmp #64
        bcs .delay
        sec
        sbc #32
        lsr
        tax
        lda #0
        rol                     ; the half, from the bit shifted out
        jsr HistPart
        inc nstep
        rts
.delay  sbc #64                 ; carry set
        jsr DelayRow
        inc nstep
        lda nstep
        cmp #80
        bne .x
        lda #0
        sta nstep
        sta over
.x      rts

; NewsStep: the turn's last stages, after rules.inc's TurnStep.
;   tstage 17, 18   the ledger into the history, slot turn & 15
;   19-34           a half row of the delay map, from where the ship is now
; Then tstage is 0.
        SUBROUTINE
NewsStep
        lda tstage
        cmp #19
        bcs .delay
        sbc #17-1               ; carry clear: tstage - 17, the half
        pha
        lda turn
        and #15
        tax
        pla
        jsr HistPart
        inc tstage
        rts
.delay  sbc #19                 ; carry set
        jsr DelayRow
        inc tstage              ; at 35 the events slice takes the turn on (EvStep)
        lda tstage
        cmp #35
        beq NHeard              ; with the delay map done: has word of Sable come?
        rts

; NLamp: a card lit a lamp (effects.inc), so the news comes sooner from
; now: tstage TS_LAMP to TS_LAMP+15, a half row of the delay map each, as
; at the end of a turn; then tstage is 0, and the chart redoes the reports.
        SUBROUTINE
NLamp   lda tstage
        sec
        sbc #TS_LAMP
        jsr DelayRow
        inc tstage
        lda tstage
        cmp #TS_LAMP+16
        bne .x
        lda #0
        sta tstage
.x      rts

; NHeard: has word that Sable paid in full reached the ship? The history
; slot as old as the Counting House's news keeps whether Sable still owes
; (model/events.py, sable_heard). Into pDH, for the draw, and the ledger,
; for the card room's endings.
        SUBROUTINE
NHeard lda #CH_SEC              ; the Counting House's delay
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #NEWSB
        jsr .one
        lda turn                ; its slot: (turn - delay) & 15 (the turn is
        sec                     ; not counted yet: history slot turn is this one)
        sbc pDH
        and #15
        tax
        lsr
        lsr
        clc
        adc #>$F000
        sta ckcsrc+1
        txa
        and #3
        lsr
        ror
        ror
        ora #L_SBSEC+1          ; Sable's owing, in that slot
        sta ckcsrc
        lda #HIST
        jsr .one
        lda pDH
        eor #1
        sta pDH
        lda #pDH                ; and into the ledger
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+L_EV+L_EVHEARD)
        sta ckcdst
        lda #>($F400+L_EV+L_EVHEARD)
        sta ckcdst+1
        lda #LEDGER
        sta ckcb
        lda #1
        sta ckcn
        jmp CkCopy
.one    sta ckcb
        lda #pDH
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #1
        sta ckcn
        jmp RamLoad



; ------------------------------------------------------------------ delay
; DelayRow: A = a half row of the map, 0-15: four sectors. Each one's
; delay into the map in bank 5: min(dist(s, ship), lamp route, 15), where the lamp route
; is the nearest lit lamp to s, a turn, and the nearest lit lamp to the
; ship (model/game.py, delay).
        SUBROUTINE
DelayRow
        asl
        asl
        sta r2                  ; the first of the four sectors
        ldx ship                ; the nearest lit lamp to the ship
        jsr NearLamp
        sta r1
        inc r1                  ; and the turn the lamps take
        ldy #0
.s      sty r0
        tya
        clc
        adc r2
        pha
        tax
        jsr NearLamp
        clc
        adc r1                  ; the lamp route
        sta pDL                 ; (SecDist uses t0)
        pla
        ldx ship
        jsr SecDist
        cmp pDL
        bcc .m
        lda pDL
.m      cmp #15
        bcc .c
        lda #15
.c      ldy r0
        sta buf,y
        iny
        cpy #4
        bne .s
        lda r2                  ; into the map
        clc
        adc #N_DELAY
        sta ckcdst
        lda #>$F400
        sta ckcdst+1
        lda #buf
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #4
        sta ckcn
        lda #NEWSB
        sta ckcb
        lda #SL_NEWS
        sta ckcs
        jmp CkCopy

; NearLamp: X = a sector. A = the sectors to the nearest lit lamp, or a
; long way (40) if none is lit. Uses t0, mb.
        SUBROUTINE
NearLamp
        stx pDL
        lda #40
        sta mb
        ldy #N_LAMPS-1
.l      lda lamps
        and NBit,y
        beq .n
        lda NLampAt,y
        ldx pDL
        sty pDH
        jsr SecDist
        ldy pDH
        cmp mb
        bcs .n
        sta mb
.n      dey
        bpl .l
        lda mb
        rts

NBit    .byte 1, 2, 4, 8

; ------------------------------------------------------------------ reports
; Report: the patrol's report (nwork 13), the Wake's (12), or Sable's (11). Where it was last reported and how
; old that is, into rpat, rpatk (or rwake, rwakek): the newest turn k back
; whose sector's delay is k or less. $FF if nothing in 16 turns (the
; model's None). model/news.py, report.
        SUBROUTINE
Report  lda #NW_REPORTS          ; nwork 13: the patrol's; 12: the Wake's; 11: Sable's
        sec
        sbc nwork
        sta r2
        dec nwork
        tax
        lda RingOf,x            ; the ring into buf
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #buf
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #16
        sta ckcn
        lda #NEWSB
        sta ckcb
        jsr RamLoad
        lda #0
        sta r0                  ; k
.k      lda turn                ; the slot k turns back: (turn - 1 - k) & 15
        clc
        sbc r0
        and #15
        tax
        lda buf,x
        sta r1                  ; where it was
        clc
        adc #N_DELAY            ; that sector's delay, from the map
        sta ckcsrc
        lda #buf+16
        sta ckcdst
        lda #1
        sta ckcn
        jsr RamLoad
        lda r0
        cmp buf+16
        bcs .got                ; delay <= k
        inc r0
        lda r0
        cmp #16
        bne .k
        lda #$FF
        sta r1
        sta r0
.got    lda r1
        ldx r2
        bne .wk
        sta rpat                ; the patrol: where, and how old
        lda r0
        sta rpatk
        rts
.wk     ldy #N_WAKEK
        cpx #2
        bne .wk2
        sta rsable              ; Sable: where, and how old, into bank 5
        ldy #N_SABLEK
        bne .age
.wk2    sta rwake               ; the Wake: where, and how old, into bank 5
.age    lda #r0
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        sty ckcdst
        lda #>$F400
        sta ckcdst+1
        lda #1
        sta ckcn
        lda #NEWSB
        sta ckcb
        lda #SL_NEWS
        sta ckcs
        jmp CkCopy

RingOf  .byte N_PRING, N_WRING, N_SRING

; ------------------------------------------------------------------ line 1
; NFact: what line 1 says of the cursor's sector under the overlay showing
; (model/news.py, fact and line1), written leftward from the line's end over
; what GmLine1 put in buf, with a space before it. T is turns. Just after
; SELECT onto MARKET, the good it is for, after the message instead.
; Uses r0-r2, mb, t0, pSL, pSH.
        SUBROUTINE
NFact   lda over
        bne .x
        lda msg
        beq .sec
        cmp #MSG_OV2
        bne .x
        jsr MktGood             ; "MARKET: GRAIN"
        tax
        inx
        ldy MktEnd,x
.b      dey                     ; back to the word's start
        lda NWords,y
        bne .b
        ldx #8
.f      iny
        lda NWords,y
        beq .x
        sta buf,x
        inx
        bne .f
.x      rts

.sec    lda #NEWSB              ; the sector's delay: how old its news is
        sta ckcb
        lda cursor              ; N_DELAY is 0
        ldy #0
        jsr NGet
        sta r0
        lda #" "                ; NGet used the line's last byte
        sta buf+23
        ldx #23
        lda ovl
        beq .danger
        cmp #2
        bcc .age
        bne .lamps
        jmp .market

.danger lda cursor              ; the patrol's report, then Sable's, then the Wake's
        cmp rpat
        bne .sb
        lda rpatk
        ldy #W_PATROL
        bne .rep
.sb     ldx #N_SABLEK
        ldy #W_SABLE
        cmp rsable
        beq .ago
.wk     cmp rwake
        bne .x
        ldx #N_WAKEK
        ldy #W_WAKE
.ago    sty r2                  ; how old: from bank 5
        txa
        ldy #0
        jsr NGet
        ldx #" "
        stx buf+23
        ldy r2
.rep    ldx #23                 ; "PATROL 3T"
        sty r2
        sta r1
        lda #"T"
        sta buf,x
        dex
        lda r1
        jsr NNum
        ldy r2
.word   jsr NWord
.sp     lda #" "
        sta buf,x
        rts

.age    lda r0                  ; "6T OLD", or NOW
        bne .old
        ldy #W_NOW
        bne .word
.old    ldy #W_TOLD
        jsr NWord
        lda r0
        jsr NNum
        jmp .sp

.lamps  ldy cursor              ; a lamp: LIT or DARK
        lda NSecLamp,y
        bmi .help
        tay
        lda lamps
        and NBit,y
        beq .dark
        ldy #W_LIT
        bne .word
.dark   ldy #W_DARK
        bne .word
.help   lda cursor              ; else what the lamps save: "3T NOT 7T"
        ldx ship
        jsr SecDist
        cmp #MAX_DELAY
        bcc .far
        lda #MAX_DELAY
.far    cmp r0
        beq .x2
        bcc .x2
        sta r1
        ldx #23
        lda #"T"
        sta buf,x
        dex
        lda r1
        jsr NNum
        ldy #W_TNOT
        jsr NWord
        lda r0
        jsr NNum
        jmp .sp
.x2     rts

.market ldy cursor              ; a port's shortage, as heard and aged to
        lda NSecPort,y          ; when the ship could be there: "ORE +40"
        bmi .x2
        sta r1                  ; the port
        lda turn                ; the history slot as old as the news:
        clc                     ; (turn - 1 - k) & 15
        sbc r0
        and #15
        tax
        and #3
        lsr
        ror
        ror
        sta mb                  ; (slot & 3) * 64
        txa
        lsr
        lsr
        sta r2                  ; its page
        lda #HIST
        sta ckcb
        lda #L_SHORT
        clc
        adc r1
        ora mb
        ldy r2
        jsr NGet
        beq .price
        sta r2                  ; good * 64 + the extra heard
        lda cursor              ; the trip
        ldx ship
        jsr SecDist
        clc
        adc r0
        IF SHORT_FALL != 4
            ECHO "NFact multiplies by SHORT_FALL as 4"
            ERR
        ENDIF
        asl                     ; * SHORT_FALL
        asl
        sta t0
        lda r2
        and #63
        sec
        sbc t0
        beq .price
        bcc .price
        ldx #23
        jsr NNum
        ldy #W_PLUS
        jsr NWord
        lda r2
        and #$C0
        asl
        rol
        rol
        tay
        lda MktEnd+1,y
        tay
        jmp .word
.price  jsr MktGood             ; else the known price of the market's good
        bmi .xs                 ; and how old: "$54 3T"
        lda #NEWSB
        sta ckcb
        lda #N_MKT
        clc
        adc r1
        ldy #0
        jsr NGet
        beq .xs
        sta r2
        ldx #23
        lda #"T"
        sta buf,x
        dex
        lda r0
        jsr NNum
        lda #" "
        sta buf,x
        dex
        lda r2
        jsr NNum
        lda #"$"
        sta buf,x
        dex
        jmp .sp
.xs     lda #" "
        sta buf+23
        rts

; NNum: A in decimal, written leftward into buf at X. Uses Y.
        SUBROUTINE
NNum    ldy #0
.s      cmp #10
        bcc .r
        sbc #10
        iny
        bne .s
.r      adc #"0"                ; carry is clear
        sta buf,x
        dex
        tya
        bne NNum
        rts

; NWord: Y = the last letter of a word in NWords, written leftward into buf
; at X.
        SUBROUTINE
NWord   lda NWords,y
        beq .x
        sta buf,x
        dex
        dey
        bne NWord
.x      rts

NWords  .byte 0, "PATROL "
W_PATROL = * - NWords - 1
        .byte 0, "WAKE "
W_WAKE  = * - NWords - 1
        .byte 0, "T OLD"
W_TOLD  = * - NWords - 1
        .byte 0, "NOW"
W_NOW   = * - NWords - 1
        .byte 0, "LIT"
W_LIT   = * - NWords - 1
        .byte 0, "DARK"
W_DARK  = * - NWords - 1
        .byte 0, "T NOT "
W_TNOT  = * - NWords - 1
        .byte 0, " +"
W_PLUS  = * - NWords - 1
        .byte 0, "NOTHING ABOARD"
W_NONE  = * - NWords - 1
        .byte 0, "GRAIN"        ; model/places.py, GOODS
W_GRAIN = * - NWords - 1
        .byte 0, "ORE"
W_ORE   = * - NWords - 1
        .byte 0, "PARTS"
W_PARTS = * - NWords - 1
        .byte 0, "SABLE "
W_SABLE = * - NWords - 1
        .byte 0
MktEnd  .byte W_NONE, W_GRAIN, W_ORE, W_PARTS   ; none, then each good

; ------------------------------------------------------------------ overlays
; NGet: A = an offset in RAM bank ckcb (0-$3FF, Y the high byte): that
; byte, in A. Uses buf+23.
        SUBROUTINE
NGet    sta ckcsrc
        tya
        clc
        adc #>$F000
        sta ckcsrc+1
        lda #buf+23
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #1
        sta ckcn
        jsr RamLoad
        lda buf+23
        rts

; MktGood: the good the market overlay is for: the one most of aboard,
; the first on a tie; $FF if the hold has no goods.
        SUBROUTINE
MktGood ldx #$FF
        lda #0
        sta t0                  ; the most so far
        ldy #0
.g      lda goods,y
        beq .n
        cmp t0
        beq .n
        bcc .n
        sta t0
        tya
        tax
.n      iny
        cpy #3
        bne .g
        txa
        rts

; OvPrep: nwork 10: ports 0-4, 9: ports 5-8. The price each knows of
; the market's good, as the ship knows it: from the history entry as old as
; its delay (model/news.py, known_price). 0 for a port that does not buy it.
        SUBROUTINE
OvPrep  lda #0
        ldx #5
        ldy nwork
        cpy #10
        beq .h
        lda #5
        ldx #9
.h      sta r0                  ; the first port
        stx r1                  ; past the last
        jsr MktGood
        sta r2
        ldx r0
.p      lda #0
        ldy r2
        bmi .put                ; nothing aboard: nothing to show
        sty pDL
        txa                     ; base price, port * 3 + good
        asl
        stx pSH
        adc pSH
        adc pDL
        tay
        lda NBase,y
        beq .put
        sta pDH
        lda #NEWSB              ; the port's delay
        sta ckcb
        ldy NPortSec,x
        tya
        ldy #0
        jsr NGet
        sta t0
        lda turn                ; the slot that old: (turn - 1 - k) & 15
        clc
        sbc t0
        and #15
        lsr
        lsr
        sta pSL                 ; its page
        lda turn
        clc
        sbc t0
        and #3
        lsr
        ror
        ror
        sta mb                  ; (slot & 3) * 64
        lda #HIST
        sta ckcb
        ldx pSH                 ; the drift: port * 3 + good
        txa
        asl
        adc pSH
        adc pDL
        ora mb
        ldy pSL
        jsr NGet
        clc
        adc pDH
        sta pDH
        lda #27                 ; the shortage: 27 + port
        clc
        adc pSH
        ora mb
        ldy pSL
        jsr NGet
        beq .ns
        sta t0
        and #$C0
        asl
        rol
        rol
        cmp pDL
        bne .ns
        lda t0
        and #63
        clc
        adc pDH
        sta pDH
.ns     lda pDH
        ldx pSH
.put    sta buf,x
        inx
        cpx r1
        beq .st
        jmp .p
.st     lda r0                  ; into bank 5
        clc
        adc #N_MKT
        sta ckcdst
        lda #>$F400
        sta ckcdst+1
        lda #buf
        clc
        adc r0
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda r1
        sec
        sbc r0
        sta ckcn
        lda #NEWSB
        sta ckcb
        lda #SL_NEWS
        sta ckcs
        jsr CkCopy
        dec nwork
        rts

; OverlayRow: row 8 - nwork of the overlay ovl: eight levels, 0-2, into
; buf (model/news.py, overlay).
        SUBROUTINE
OverlayRow
        lda #8
        sec
        sbc nwork
        asl
        asl
        asl
        sta r2                  ; the row's first sector
        lda #NEWSB              ; its delays into buf+8
        sta ckcb
        lda r2
        clc
        adc #N_DELAY
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #buf+8
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #8
        sta ckcn
        jsr RamLoad
        lda ovl
        beq .danger
        cmp #2
        bcc .news
        bne .lamps
        jmp .market
.news   ldx #7                  ; fresh 0-2 bright, 3-6 middle, older dim
.n      ldy #2
        lda buf+8,x
        cmp #3
        bcc .np
        dey
        cmp #7
        bcc .np
        dey
.np     sty buf,x
        dex
        bpl .n
        rts
.lamps  ldx #0
.l      stx r0
        txa
        clc
        adc r2
        tay                     ; the sector
        lda NSecLamp,y
        bmi .nl
        tax                     ; a lamp: lit bright, dark dim
        lda NBit,x
        ldx r0
        and lamps
        beq .zero
        lda #2
        bne .lp
.nl     tya                     ; else middle where the lamps bring news sooner
        ldx ship
        jsr SecDist
        cmp #15
        bcc .lm
        lda #15
.lm     ldx r0
        cmp buf+8,x
        beq .zero
        bcc .zero
        lda #1
        bne .lp
.zero   lda #0
.lp     sta buf,x
        inx
        cpx #8
        bne .l
        rts
.danger ldx #0                  ; the Choir and the Wake middle; round the
.d      stx r0                  ; patrol's report bright, and middle as far
        txa                     ; as it could have got since
        clc
        adc r2
        sta r1                  ; the sector
        tay
        lda NChoir,y
        cpy rwake
        bne .dw
        lda #1
.dw     sta pDH
        lda rpat
        bmi .dp
        lda r1
        ldx rpat
        jsr SecDist
        cmp #2
        bcs .dm
        lda #2
        bne .ds
.dm     cmp rpatk
        beq .d1
        bcs .dp
.d1     lda #1
        cmp pDH
        bcc .dp
        sta pDH
.dp     lda pDH
.ds     ldx r0
        sta buf,x
        inx
        cpx #8
        bne .d
        rts
.market lda #NEWSB              ; the prices, and the best of them
        sta ckcb
        lda #N_MKT
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #buf+8
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #9
        sta ckcn
        jsr RamLoad
        lda #0
        ldx #8
.b      cmp buf+8,x
        bcs .bn
        lda buf+8,x
.bn     dex
        bpl .b
        sta t0                  ; the best
        ldx #0
.mk     txa
        clc
        adc r2
        tay
        lda NSecPort,y
        bmi .m0
        tay
        lda buf+8,y
        beq .m0
        cmp t0
        lda #1
        bcc .mp
        lda #2
        bne .mp
.m0     lda #0
.mp     sta buf,x
        inx
        cpx #8
        bne .mk
        rts
