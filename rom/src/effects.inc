; The effects slice (decisions 28, 30): an answer's effects, by FarCall
; from the card room. The card's own (gauges, money, goods, trust, the crew,
; flags, a lamp, the next card, an ending) were the card slice's until the
; world's came (the patrol, a port's shortage, Sable's purse) and it had no
; room for them.

; EfApply: cbuf = the answer's effects, (op, argument) pairs ending in $FF.
; Applies them, r1 = the card they lead to or $FF, and puts the cards' state
; (cfl, ctr, cgo, and cfl2) back into the ledger.
        SUBROUTINE
EfApply lda #$FF
        sta r1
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
.done   lda #L_EV               ; flags, trust, gone
        ldx #cfl
        ldy #3
        jsr EfPut
        lda #L_EV+L_EVFLAGS2
        ldx #cfl2
        ldy #1
        ; fall into EfPut

; EfPut: Y bytes from zero page at X into the ledger at offset A.
; EfGet: Y bytes from the ledger at offset A to zero page at X.
EfPut   sta ckcdst
        lda #>$F400
        sta ckcdst+1
        stx ckcsrc
        lda #0
        sta ckcsrc+1
        sty ckcn
        lda #LEDGER
        sta ckcb
        jmp CkCopy
EfGet   sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        stx ckcdst
        lda #0
        sta ckcdst+1
        sty ckcn
        lda #LEDGER
        sta ckcb
        jmp RamLoad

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
        lda EfBit,x
        ora cgo
        sta cgo
        rts
.set    cmp #E_SET
        bne .clr
        jsr EfFlag
        ora cfl,x
        sta cfl,x
        rts
.clr    cmp #E_CLEAR
        bne .light
        jsr EfFlag
        eor #$FF
        and cfl,x
        sta cfl,x
        rts
.light  cmp #E_LIGHT
        bne .next
        ldx #N_LAMPS-1
.lp     lda CdLampSec,x
        cmp ship
        bne .nl
        lda EfBit,x
        ora lamps
        sta lamps
        lda #TS_LAMP            ; the delay map again, once the chart is back
        sta pSL                 ; (ChartInit: tstage is the chart's own)
        lda #L_EV+L_RELAMP
        ldx #pSL
        ldy #1
        jmp EfPut
.nl     dex
        bpl .lp
        rts
.next   cmp #E_NEXT
        bne .end
        lda r2
        sta r1
        rts
.end    cmp #E_END
        bne .world
        lda r2
        sta over
        rts
.world  jmp EfWorld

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


; EfFlag: flag r2 (0-15): A = its bit, X = its byte, from cfl (0) or cfl2.
        SUBROUTINE
EfFlag  lda r2
        and #7
        tax
        lda EfBit,x
        ldx #0
        ldy r2
        cpy #8
        bcc .x
        ldx #cfl2-cfl
.x      rts

EfBit   .byte 1, 2, 4, 8, 16, 32, 64, 128

; EfWorld: the world's effects (model/events.py, apply), op r0, argument r2.
        SUBROUTINE
EfWorld cmp #E_SHORT
        beq .short
        bcs .sable
        ldx #0                  ; E_PATROL: +n hunts n turns, -n leaves be n
        lda r2
        bpl .hunt
        eor #$FF
        clc
        adc #1
        stx pSL                 ; chase 0
        sta pSL+1               ; cool n
        jmp .pw
.hunt   sta pSL                 ; chase n
        stx pSL+1               ; cool 0
.pw     lda #L_PATROL+3
        ldx #pSL
        ldy #2
        jmp EfPut
.short  lda r2                  ; port * 4 + good: good * 64 + SHORT_START
        and #3
        lsr
        ror
        ror
        ora #SHORT_START
        sta pSL
        lda r2
        lsr
        lsr
        clc
        adc #L_SHORT
        ldx #pSL
        ldy #1
        jmp EfPut
.sable  lda credit              ; E_SABLE: Sable's credit, as the player's
        sta pSH                 ; moves (CdMoney), with the player's kept
        lda credit+1
        sta pSH+1
        lda #L_SABLE+SB_CREDIT
        ldx #credit
        ldy #2
        jsr EfGet
        ldx #0
        jsr CdMoney
        lda #L_SABLE+SB_CREDIT
        ldx #credit
        ldy #2
        jsr EfPut
        lda pSH
        sta credit
        lda pSH+1
        sta credit+1
        rts
