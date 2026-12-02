; The events slice: how a turn ends, and the card it draws (spec, "Events";
; decisions 28; model/events.py). The chart runs EvStep as the turn's last
; stages, after the news (tstage 35 on):
;
;   35       the turn counter goes up and the endings are checked (EvEnds)
;   36       what the conditions read, worked out into buf (EvVals)
;   37-44    the first pass, 5 cards a stage: the first sure card that can
;            be shown is the card; else count the pool cards that can
;   45       if any: a coin for whether one shows, and one for which
;   46-53    the second pass, to find that one
;   54       the card is marked shown and kept in the ledger; then the room
;
; EvEnds and Stranded are also called from the card room and the port.
; During a turn the chart draws no text, so the draw keeps its place in the
; kit's text bytes between stages, and its values in buf.

EV_ENDS         = 35
EV_VALS         = 36
EV_PASS1        = 37
EV_PER          = 5             ; cards a stage
EV_COIN         = EV_PASS1 + 8
EV_PASS2        = EV_COIN + 1
EV_DONE         = EV_PASS2 + 8
        IF N_CARDS > 8 * EV_PER
            ECHO "the draw's passes cover 40 cards"
            ERR
        ENDIF
evn     = pSH                   ; pool cards that can be shown; then which one
evc     = pSH+1                 ; the card found, or $FF
evp     = tptr                  ; a card's conditions
evi     = r0                    ; the card being tried
eve     = r1                    ; the stage's last card + 1
evk     = r2                    ; pool cards passed in the second pass

; buf while the draw runs: the 16 values a condition reads directly
; (V_FUEL to V_JOBS), then the ledger's flags, trust, gone and shown bits.
EB_FLAGS        = 16
EB_TRUST        = 17
EB_GONE         = 18
EB_SHOWN        = 19            ; 5 bytes, to buf+23

        SUBROUTINE
EvStep  lda tstage
        cmp #EV_VALS
        bcs .v
        inc turn                ; 35: the turn is over
        jsr EvEnds
        txa
        beq .on
        stx over
        lda #ROOM_CARD          ; the ending's screen
        sta nextroom
        lda docked
        and #1
        sta docked
        lda #0
        sta tstage
        rts
.on     inc tstage
        rts
.v      bne .p1
        jsr EvVals              ; 36
        lda #0
        sta evn
        lda #$FF
        sta evc
        inc tstage
        rts
.p1     cmp #EV_COIN
        bcs .coin
        jsr EvRange             ; 37-44
        jsr EvPass1
        lda evc
        bpl .found
        lda tstage
        cmp #EV_COIN-1
        bne .more
        lda evn
        beq .none
.more   inc tstage
        rts
.found  lda #EV_DONE
        sta tstage
        rts
.coin   bne .p2
        lda #EVENT_CHANCE       ; 45
        jsr EvChance
        bcs .none
        lda evn
        jsr EvBelow
        sta evn                 ; the one to find, counted from 0
        lda #0
        sta evk
        inc tstage
        rts
.p2     cmp #EV_DONE
        bcs .done
        jsr EvRange             ; 46-53
        jsr EvPass2
        lda evc
        bpl .found
        inc tstage
        rts
.none   lda #$FF
        sta evc
.done   lda evc                 ; 54
        bmi .room
        jsr EvMark
        lda #ROOM_CARD
        sta nextroom
        jmp .end
.room   lda docked              ; no card: the port, if the ship just docked
        bpl .end
        and #1
        sta docked
        lda #ROOM_PORT
        sta nextroom
.end    lda #0
        sta tstage
        rts

; EvRange: the stage's cards, EV_PER a stage: evi = first, eve = last + 1.
        SUBROUTINE
EvRange lda tstage
        cmp #EV_PASS2
        bcc .a
        sbc #EV_PASS2-EV_PASS1
.a      sec
        sbc #EV_PASS1
        sta evi                 ; * 5
        asl
        asl
        adc evi
        sta evi
        clc
        adc #EV_PER
        cmp #N_CARDS
        bcc .b
        lda #N_CARDS
.b      sta eve
        rts

; EvPass1: cards evi to eve-1. The first sure one that can be shown is
; evc; pool ones that can be counted in evn.
        SUBROUTINE
EvPass1 lda evi
        cmp eve
        bcs .x
        jsr EvCan
        bcc .next
        ldx evi
        lda EvKind,x
        lsr
        bcc .pool
        stx evc                 ; sure: this is the card
        rts
.pool   inc evn
.next   inc evi
        bne EvPass1
.x      rts

; EvPass2: the evn'th pool card that can be shown, counting from 0 in evk.
        SUBROUTINE
EvPass2 lda evi
        cmp eve
        bcs .x
        jsr EvCan
        bcc .next
        lda evk
        cmp evn
        beq .got
        inc evk
.next   inc evi
        bne EvPass2
.x      rts
.got    lda evi
        sta evc
        rts

; EvCan: card evi. Carry set if it can be shown now: not a lead card, not
; shown already unless it may come again, and every condition holds.
        SUBROUTINE
EvCan   ldx evi
        lda EvKind,x
        and #2                  ; lead: only by an answer
        bne .no
        lda EvKind,x
        and #4                  ; again
        bne .cond
        txa                     ; shown?
        lsr
        lsr
        lsr
        tay
        txa
        and #7
        tax
        lda buf+EB_SHOWN,y
        and EvBit,x
        bne .no
.cond   ldx evi
        lda EvCondLo,x
        sta evp
        lda EvCondHi,x
        sta evp+1
        ldy #0
.c      lda (evp),y             ; the value, or $FF: no more
        cmp #$FF
        beq .yes
        jsr EvVal
        iny
        cmp (evp),y             ; under lo?
        bcc .no
        iny
        sta t0
        lda (evp),y             ; over hi?
        cmp t0
        bcc .no
        iny
        bne .c
.yes    sec
        rts
.no     clc
        rts

; EvVal: A = a value's number: its value in A. Keeps X and Y.
        SUBROUTINE
EvVal   cmp #V_TRUST
        bcs .bits
        stx t0
        tax
        lda buf,x
        ldx t0
        rts
.bits   stx t0
        cmp #V_SABLE
        bne .b2
        lda pDH                 ; word that Sable has paid (EvVals)
        rts
.b2     cmp #V_GONE
        bcs .gone
        sbc #V_TRUST-1          ; carry clear: the crew member, 0-3
        asl                     ; two bits each
        tax
        lda buf+EB_TRUST
        jmp .sh
.gone   cmp #V_FLAG
        bcs .flag
        sbc #V_GONE-1           ; carry clear
        tax
        lda buf+EB_GONE
        jmp .bit
.flag   sbc #V_FLAG             ; carry set: the flag, 0-15
        cmp #8
        bcs .f2
        tax
        lda buf+EB_FLAGS
        jmp .bit
.f2     sbc #8                  ; carry set
        tax
        lda pDH+1               ; flags 8-15 (EvVals)
.bit    dex                     ; bit x of A
        bmi .b1
        lsr
        jmp .bit
.b1     and #1
        ldx t0
        rts
.sh     dex
        bmi .s1
        lsr
        jmp .sh
.s1     and #3
        ldx t0
        rts

EvBit   .byte 1, 2, 4, 8, 16, 32, 64, 128

; EvVals: the values the conditions read, into buf (model/events.py,
; value). The ledger's jobs aboard and the Wake first, then the rest.
        SUBROUTINE
EvVals  lda #L_CARGO            ; the jobs aboard: a dest that is not $FF
        ldx #MAX_CARGO*JOB_SIZE
        jsr EvLoad
        ldy #0
        ldx #0
.j      lda buf,x
        cmp #$FF
        beq .nj
        iny
.nj     txa
        clc
        adc #JOB_SIZE
        tax
        cpx #MAX_CARGO*JOB_SIZE
        bne .j
        sty evk
        lda #L_WAKE
        ldx #1
        jsr EvLoad
        ldx #0                  ; at the Wake?
        lda buf
        cmp ship
        bne .w
        inx
.w      stx buf+V_WAKE
        lda evk
        sta buf+V_JOBS
        lda fuel
        sta buf+V_FUEL
        lda hull
        sta buf+V_HULL
        lda turn
        sta buf+V_TURN
        lda goods
        sta buf+V_GOOD
        lda goods+1
        sta buf+V_GOOD+1
        lda goods+2
        sta buf+V_GOOD+2
        jsr EvHold              ; A = units aboard, Y = the hold's size
        sta buf+V_HOLD
        sta t0
        tya
        sec
        sbc t0
        sta buf+V_ROOM
        lda credit+1
        ldx credit
        jsr EvSixteen
        sta buf+V_CREDIT
        lda owed+1
        ldx owed
        jsr EvSixteen
        sta buf+V_OWED
        ldx ship
        jsr EvPortOf
        sta buf+V_PORT
        lda docked
        and #1
        sta buf+V_DOCKED
        lda #0                  ; the Choir, and a lamp: 0 none, 1 dark, 2 lit
        sta buf+V_CHOIR
        sta buf+V_LAMP
        ldy #N_SPOTS-1
.sp     lda EvSpotSec,y
        cmp ship
        bne .ns
        lda EvSpotWhat,y        ; 0: the Choir; else the lamp's bit
        bne .lp
        inc buf+V_CHOIR
        bne .ns
.lp     and lamps
        beq .dark
        lda #1
        sta buf+V_LAMP
.dark   inc buf+V_LAMP
.ns     dey
        bpl .sp
        lda #L_EV+L_EVHEARD     ; word that Sable has paid (news.inc, NHeard),
        sta ckcsrc              ; and the story flags 8-15 after it
        lda #pDH
        ldx #2
        jsr EvLoadTo
        lda #L_EV               ; flags, trust, gone, shown
        ldx #EB_SHOWN+SHOWN_BYTES-EB_FLAGS
        stx t0
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #buf+EB_FLAGS
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda t0
        sta ckcn
        lda #LEDGER
        sta ckcb
        jmp RamLoad

; EvPortOf: X = a sector: A = the port there, or $FF (flags set by it).
        SUBROUTINE
EvPortOf
        txa
        ldy #N_PORTS-1
.l      cmp EvPortSec,y
        beq .f
        dey
        bpl .l
.f      tya
        rts

; EvHold: A = units aboard (the goods and the jobs' cargo), Y = the hold's size.
        SUBROUTINE
EvHold  lda goods
        clc
        adc goods+1
        adc goods+2
        adc cargo
        ldy #HOLD_MAX
        pha
        lda upg
        lsr
        bcc .x
        ldy #HOLD_MAX+HOLD_UP
.x      pla
        rts

; EvSixteen: A:X = a 16-bit amount: min(255, it >> 4) in A.
        SUBROUTINE
EvSixteen
        cmp #$10
        bcs .big
        stx t0
        asl t0                  ; (hi << 4) | (lo >> 4)
        rol
        asl t0
        rol
        asl t0
        rol
        asl t0
        rol
        rts
.big    lda #255
        rts

; EvLoad: A = an offset in the ledger, X = how many bytes: into buf.
; EvLoadTo: ckcsrc = the offset, A = where in zero page, X = how many.
        SUBROUTINE
EvLoad  sta ckcsrc
        lda #buf
EvLoadTo
        stx ckcn
        sta ckcdst
        lda #>$F000
        sta ckcsrc+1
        lda #0
        sta ckcdst+1
        lda #LEDGER
        sta ckcb
        jmp RamLoad

; EvMark: card evc is shown: its bit in the ledger, and it is the card.
        SUBROUTINE
EvMark  lda evc
        lsr
        lsr
        lsr
        tay
        lda evc
        and #7
        tax
        lda buf+EB_SHOWN,y
        ora EvBit,x
        sta buf+EB_SHOWN,y
        lda #<($F400+L_EV+EB_SHOWN-EB_FLAGS)
        sta ckcdst
        lda #>($F400+L_EV+EB_SHOWN-EB_FLAGS)
        sta ckcdst+1
        lda #buf+EB_SHOWN
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #LEDGER
        sta ckcb
        lda #SHOWN_BYTES
        sta ckcn
        jsr CkCopy
        lda #<($F400+L_EV+L_EVCARD)   ; and the card, for the card room
        sta ckcdst
        lda #>($F400+L_EV+L_EVCARD)
        sta ckcdst+1
        lda #evc
        sta ckcsrc
        lda #1
        sta ckcn
        jmp CkCopy

; ------------------------------------------------------------------ endings
; EvEnds: how the game ends now, if it does, in the model's order
; (game.py, _check_endings): X = END_, or 0. Uses buf.
        SUBROUTINE
EvEnds  ldx #END_PAID
        lda owed
        ora owed+1
        beq .x
        ldx #END_BROKEUP
        lda hull
        beq .x
        lda #L_EV+2             ; who has gone
        ldx #1
        jsr EvLoad
        ldx #END_ALONE
        lda buf
        cmp #15
        beq .x
        jsr Stranded
        ldx #END_STRANDED
        tya
        bne .x
        ldx #0
        lda turn
        cmp #LOAN_TURNS+1
        bcc .x
        lda docked              ; the grace: docked at the Counting House on
        and #1                  ; the last turn, the ship may still pay
        beq .seize
        lda ship
        cmp #CH_SEC
        bne .seize
        lda dturn
        cmp #LOAN_TURNS
        bne .seize
        lda turn
        cmp #LOAN_TURNS+1
        beq .x
.seize  ldx #END_SEIZED
.x      rts

; Stranded: no fuel, and no way to get any: out in space, or at a port
; with credit under FUEL_PRICE and nothing to sell or deliver there.
; Returns Y = 1 if stranded, else 0: FarCall gives back Y, not A.
        SUBROUTINE
Stranded
        lda fuel
        bne .no
        ldx ship
        jsr EvPortOf
        bmi .yes
        sta tport
        lda credit+1
        bne .no
        lda credit
        cmp #FUEL_PRICE
        bcs .no
        lda tport               ; anything aboard this port buys?
        asl
        adc tport
        tay
        ldx #0
.g      lda goods,x
        beq .ng
        lda EvBase,y
        bne .no
.ng     iny
        inx
        cpx #3
        bne .g
        lda #L_CARGO            ; a job for here, still in time?
        ldx #MAX_CARGO*JOB_SIZE
        jsr EvLoad
        ldx #0
.c      lda buf,x
        cmp tport
        bne .nc
        lda turn
        cmp buf+4,x
        beq .no
        bcc .no
.nc     txa
        clc
        adc #JOB_SIZE
        tax
        cpx #MAX_CARGO*JOB_SIZE
        bne .c
.yes    ldy #1
        rts
.no     ldy #0
        rts

; ------------------------------------------------------------------ the coin
; As the rules' (rules.inc): the model's register, eight steps at a time.
        SUBROUTINE
EvRand8 ldy rng
        lda rng+1
        eor EvRngLo,y
        sta rng
        lda EvRngHi,y
        sta rng+1
        lda rng
        rts

; EvBelow: A = n (1-255): (coin * n) >> 8. EvChance: A = k: carry clear k in 256.
        SUBROUTINE
EvBelow sta t1
        jsr EvRand8
        sta t0
        lda #0
        sta pDL
.a      clc
        adc t0
        bcc .n
        inc pDL
.n      dec t1
        bne .a
        lda pDL
        rts

        SUBROUTINE
EvChance sta t1
        jsr EvRand8
        cmp t1
        rts
