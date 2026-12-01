; The news: the patrol, the history of the last 16 turns, how old each
; sector's news is, and the reports of the patrol and the Wake. In its own
; slice, reached by FarCall from the chart. model/news.py is the reference.

; NLedLoad, NLedStore: as rules.inc's LedLoad and LedStore, in this slice.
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

        SUBROUTINE
NLedStore
        sta ckcdst
        lda #>$F400
        sta ckcdst+1
        lda #buf
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        stx ckcn
        lda #LEDGER
        sta ckcb
        lda #SL_NEWS
        sta ckcs
        jmp CkCopy

; Patrol: the Ledger's cutter, as model/game.py's _patrol_turn. Cooling
; after an inspection, it leaves the ship alone; otherwise within 2 sectors
; of the ship it chases for CHASE_TURNS turns. Chasing, it steps toward the
; ship; else along its beat, turning at the ends. Ending on the ship's
; sector, not cooling, it fines the ship and cools. buf: the ledger's
; patrol record, sector, beat place, beat way, chase, cool.
        SUBROUTINE
Patrol  lda #L_PATROL
        ldx #5
        jsr NLedLoad
        lda buf+4
        beq .warm
        dec buf+4
        jmp .move
.warm   lda buf
        ldx ship
        jsr SecDist
        cmp #3
        bcs .move
        lda #CHASE_TURNS
        sta buf+3
.move   lda buf+3
        beq .beat
        dec buf+3
        ldx ship
        jmp .step
.beat   ldy buf+1
        lda NBeatAt,y
        cmp buf
        bne .head
        tya                     ; at the place: on to the next, turning at
        clc                     ; either end
        adc buf+2
        bmi .turn
        cmp #BEAT_LEN
        bcc .on
.turn   lda #0
        sec
        sbc buf+2
        sta buf+2
        tya
        clc
        adc buf+2
.on     sta buf+1
        tay
.head   ldx NBeatAt,y
.step   lda buf
        jsr StepToward
        sta buf
        cmp ship
        bne .st
        lda buf+4
        bne .st
        lda credit+1            ; the fine: FINE, or all the credit if less
        bne .fine
        lda credit
        cmp #FINE
        bcs .fine
        lda #0
        sta credit
        beq .cool
.fine   lda credit
        sec
        sbc #FINE
        sta credit
        bcs .cool
        dec credit+1
.cool   lda #0
        sta buf+3
        lda #COOL_TURNS
        sta buf+4
.st     inc tstage
        lda #L_PATROL
        ldx #5
        jmp NLedStore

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

; StepToward: A = a sector, X = another. Returns in A the sector one step
; from the first toward the second: along the longer way, across on a tie.
; Uses pSL, pSH, pDH.
        SUBROUTINE
StepToward
        sta pDH
        txa
        and #7
        sta pSL
        lda pDH
        and #7
        sta t0
        lda pSL
        sec
        sbc t0
        sta pSL                 ; dx, signed
        txa
        lsr
        lsr
        lsr
        sta pSH
        lda pDH
        lsr
        lsr
        lsr
        sta t0
        lda pSH
        sec
        sbc t0
        sta pSH                 ; dy, signed
        ora pSL
        beq .same
        lda pSL                 ; |dx|
        bpl .ax
        eor #$FF
        clc
        adc #1
.ax     sta t0
        lda pSH                 ; |dy|
        bpl .ay
        eor #$FF
        clc
        adc #1
.ay     cmp t0                  ; |dy| > |dx|: along y
        beq .xw
        bcs .yw
.xw     lda pSL
        bmi .left
        inc pDH
        jmp .same
.left   dec pDH
        jmp .same
.yw     lda pDH
        ldx pSH
        bmi .up
        clc
        adc #8
        bne .y
.up     sec
        sbc #8
.y      sta pDH
.same   lda pDH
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
        inc tstage
        lda tstage
        cmp #35
        bne .x
        lda #0
        sta tstage
.x      rts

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
; Report: the patrol's report (nwork 12), or the Wake's (11). Where it was last reported and how
; old that is, into rpat, rpatk (or rwake, rwakek): the newest turn k back
; whose sector's delay is k or less. $FF if nothing in 16 turns (the
; model's None). model/news.py, report.
        SUBROUTINE
Report  lda #NW_REPORTS          ; nwork 12: the patrol's; 11: the Wake's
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
.wk     sta rwake               ; the Wake: where
        rts

RingOf  .byte N_PRING, N_WRING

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
