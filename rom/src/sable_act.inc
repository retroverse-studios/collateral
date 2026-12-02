; Sable's turn, its second slice: choosing, and a port's actions (sable.inc
; has the first: the swap, what Sable knows, and planning). The chart runs
; this slice while tstage is SB_RUN2; a step that belongs to the other slice
; hands back to it.

        SUBROUTINE
SableAct
        ldx SB_SUB
        cpx #S_CHOOSE
        bcc .back
        cpx #S_MOVE+1
        bcs .back
        lda SxStepHi-S_CHOOSE,x
        pha
        lda SxStepLo-S_CHOOSE,x
        pha
        rts
.back   lda #SB_RUN
        sta tstage
        rts

SxStepLo .byte <(SbChoose-1), <(SbAct-1), <(SbAfter-1), <(SbMove-1)
SxStepHi .byte >(SbChoose-1), >(SbAct-1), >(SbAfter-1), >(SbMove-1)

; SxOut: Sable's turn is over: the first slice swaps the ships back.
SxOut   lda #SB_OUT
        sta tstage
        rts

; SbPlanTo: A = the step to go back to: plan now.
SbPlanTo
        sta SB_RET
        lda #S_PLAN
        sta SB_SUB
        rts

; SbChoose: no goal? Plan one first (model/sable.py, choose).
        SUBROUTINE
SbChoose
        lda #S_ACT
        ldx SB_GOAL
        bmi SbPlanTo
        sta SB_SUB
        rts

; SbAct: docked at a port, what it came for and what it can do there, a
; free action at a time; then what takes the turn (SbMove).
        SUBROUTINE
SbAct   jsr SxPortHere
        stx SB_PORT
        txa
        bmi .move
        lda docked
        and #1
        beq .move
        lda #0                  ; came: docked at its goal
        cpx SB_GOAL
        bne .c
        lda #1
.c      sta SB_CAME
        jsr SbDeliverHere       ; deliver whatever is due here
        bcs .free
        lda SB_CAME
        beq .pay
        lda SB_WHY
        cmp #WHY_SELL
        bne .pay
        jsr SbSellHere
        bcs .free
.pay    jsr SbPayHere
        bcs .free
        lda SB_CAME
        beq .fuel
        jsr SbTakeHere
        bcs .free
        lda SB_WHY
        cmp #WHY_BUY
        bne .fuel
        jsr SbBuyHere
        bcs .free
.fuel   jsr SbFuelHere
        bcs .free
        lda SB_CAME
        beq .move
        lda #S_AFTER            ; done here: plan afresh
        jmp SbPlanTo
.move   lda #S_MOVE
        sta SB_SUB
        rts
.free   inc SB_N                ; a free action: another, unless that is all
        lda SB_N
        cmp #SB_MAX_ACTIONS
        bcs .end
        lda #S_CHOOSE
        sta SB_SUB
        rts
.end    jmp SxOut

; SbAfter: the plan made where it came to: not to stay where it is.
        SUBROUTINE
SbAfter lda SB_GOAL
        cmp SB_PORT
        bne .m
        lda #$FF
        sta SB_GOAL
        jmp SxOut               ; it waits
.m      lda #S_MOVE
        sta SB_SUB
        rts

; SbMove: the action that takes the turn: wait, dock, or fly a sector
; toward the goal; for fuel first if the goal is too far.
        SUBROUTINE
SbMove  lda SB_GOAL
        bmi .none
        lda SB_WHY
        cmp #WHY_FUEL
        beq .p
        ldx SB_GOAL
        lda SxPortSec,x
        ldx ship
        jsr SxDist
        cmp fuel
        beq .p
        bcc .p
        jsr SxNearest           ; too far: fuel first
        stx SB_GOAL
        lda #WHY_FUEL
        sta SB_WHY
.p      jsr SxPortHere
        cpx SB_GOAL
        bne .go
        lda docked
        and #1
        beq .go
.none   lda #$FF                ; nothing to do, or there: it waits
        sta SB_GOAL
.out    jmp SxOut
.go     ldx SB_GOAL
        lda SxPortSec,x
        cmp ship
        bne .fly
        lda #1                  ; there: it docks
        sta docked
        lda turn
        sta dturn
        jmp SxOut
.fly    tax
        lda ship
        jsr SbStep
        sta r0                  ; the sector
        tax
        ldy #1                  ; its fuel
        lda SxChoir,x
        beq .c
        ldy #CHOIR_FUEL
.c      sty r1
        lda fuel
        cmp r1
        bcc .out                ; not enough: it waits
        sbc r1
        sta fuel
        lda r0
        sta ship
        lda #0
        sta docked
        ldx r0
        lda SxChoir,x
        beq .out
        lda #SB_COIN            ; the Choir's coin, by the rules' own code
        sta tstage
        rts

; SbDeliverHere: every job aboard for this port; paid if in time.
        SUBROUTINE
SbDeliverHere
        lda #0
        sta SB_HOW              ; how many
        tax
.j      jsr SxJob
        lda SB_J
        cmp SB_PORT
        bne .n
        lda SB_J+4              ; due, at least the turn: paid
        cmp turn
        bcc .late
        lda SB_J+2
        ldy SB_J+3
        jsr SbEarn
.late   lda cargo
        sec
        sbc SB_J+1
        sta cargo
        lda #$FF
        sta SB_J
        ldx SB_SLOT
        jsr SxJobSave
        inc SB_HOW
.n      ldx SB_SLOT
        inx
        cpx #MAX_CARGO
        bne .j
        lda SB_HOW
        beq .no
        sec
        rts
.no     clc
        rts

; SbTakeHere: the job on this port's board, if it fits and a slot is free.
        SUBROUTINE
SbTakeHere
        lda SB_PORT             ; the board: L_JOBS + port * 5
        asl
        asl
        adc SB_PORT
        adc #L_JOBS
        sta tcol
        ldx #JOB_SIZE
        ldy #SB_J
        jsr SxLedLoad
        lda SB_J
        cmp #$FF
        beq .no
        jsr SxRoom
        cmp SB_J+1
        bcc .no
        ldx #0                  ; a free slot
.f      stx SB_SLOT
        jsr SxSlot
        ldx #1
        ldy #tlen
        jsr SxLedLoad
        lda tlen
        cmp #$FF
        beq .got
        ldx SB_SLOT
        inx
        cpx #MAX_CARGO
        bne .f
.no     clc
        rts
.got    ldx SB_SLOT
        jsr SxJobSave           ; the job aboard
        lda cargo
        clc
        adc SB_J+1
        sta cargo
        lda #$FF                ; and off the board
        sta SB_J
        lda #SB_J
        ldx tcol
        ldy #1
        jsr SxLedSave
        sec
        rts

; SbSellHere: all of the first good aboard that sells here.
        SUBROUTINE
SbSellHere
        ldy #0
.g      sty r2
        lda goods,y
        beq .n
        ldx SB_PORT
        jsr SxPrice
        bne .sell
        ldy r2
.n      iny
        cpy #3
        bne .g
        clc
        rts
.sell   sta pSL                 ; what it fetches: units * price
        ldy r2
        lda goods,y
        sta r0
        jsr SxMul8
        lda pDL
        ldy pDL+1
        jsr SbEarn
        ldy r2
        lda #0
        sta goods,y
        lda r0                  ; the price falls a step a TRADE_PUSH units
        lsr
        lsr
        eor #$FF
        clc
        adc #1
        ldx SB_PORT
        ldy r2
        jsr SbPush
        ldx SB_PORT             ; and a shortage of it eases
        txa
        clc
        adc #L_SHORT
        sta tcol
        ldy #0
        ldx #LEDGER
        jsr SxPeek
        beq .x
        lsr
        lsr
        lsr
        lsr
        lsr
        lsr
        cmp r2
        bne .x
        lda r0                  ; extra - SHORT_FILL * units
        asl
        sta t0
        lda tlen
        and #63
        sec
        sbc t0
        beq .gone
        bcc .gone
        sta t0
        lda r2
        lsr
        ror
        ror
        ora t0
        bne .put
.gone   lda #0
.put    sta tlen
        ldx tcol
        ldy #0
        lda #LEDGER
        jsr SxPoke
.x      sec
        rts

; SbPayHere: at the Counting House, all it can over the reserve.
        SUBROUTINE
SbPayHere
        lda SB_PORT
        cmp #COUNTING_HOUSE
        bne .no
        lda credit              ; n = min(owed, credit - RESERVE), if over 0
        sec
        sbc #SB_RESERVE
        sta pDL
        lda credit+1
        sbc #0
        sta pDL+1
        bcc .no
        ora pDL
        beq .no
        lda pDL
        cmp owed
        lda pDL+1
        sbc owed+1
        bcc .n
        lda owed
        sta pDL
        lda owed+1
        sta pDL+1
.n      lda pDL
        ora pDL+1
        beq .no
        lda credit
        sec
        sbc pDL
        sta credit
        lda credit+1
        sbc pDL+1
        sta credit+1
        lda owed
        sec
        sbc pDL
        sta owed
        lda owed+1
        sbc pDL+1
        sta owed+1
        sec
        rts
.no     clc
        rts

; SbBuyHere: the good this port makes: min(room, (credit - RESERVE) / price).
        SUBROUTINE
SbBuyHere
        ldx SB_PORT
        ldy SxMakes,x
        bmi .no
        sty r2
        jsr SxPrice
        sta r1                  ; the price
        jsr SxRoom              ; it must have room, and credit for one
        sta mw
        beq .no
        lda credit+1
        bne .ok
        lda credit
        cmp r1
        bcc .no
.ok     lda credit              ; cash over the reserve, a unit at a time
        sec
        sbc #SB_RESERVE
        sta pDL
        lda credit+1
        sbc #0
        sta pDL+1
        bcc .no
        ldx #0
.u      cpx mw
        beq .d
        lda pDL
        sec
        sbc r1
        sta pDL
        lda pDL+1
        sbc #0
        sta pDL+1
        bcc .d
        inx
        bne .u
.d      txa
        beq .no
        sta r0
        lda #$FF                ; bought: plan afresh after
        sta SB_GOAL
        lda r1                  ; the cost
        sta pSL
        lda r0
        jsr SxMul8
        lda credit
        sec
        sbc pDL
        sta credit
        lda credit+1
        sbc pDL+1
        sta credit+1
        ldy r2
        lda goods,y
        clc
        adc r0
        sta goods,y
        lda r0                  ; the price rises a step a TRADE_PUSH units
        lsr
        lsr
        ldx SB_PORT
        ldy r2
        jsr SbPush
        sec
        rts
.no     clc
        rts

; SbFuelHere: under 10 fuel, as much as the tank takes and it can pay for.
        SUBROUTINE
SbFuelHere
        lda fuel
        cmp #2*SB_FUEL_LOW
        bcs .no
        lda #FUEL_MAX           ; the tank
        ldx upg
        cpx #2
        bcc .t
        lda #FUEL_MAX+TANK_UP
.t      sec
        sbc fuel
        beq .no
        sta r0                  ; room in the tank
        lda credit+1            ; credit / FUEL_PRICE (4)
        lsr
        sta t0
        lda credit
        ror
        lsr t0
        ror
        ldx t0
        bne .n
        cmp r0
        bcs .n
        sta r0
.n      lda r0
        beq .no
        clc
        adc fuel
        sta fuel
        lda r0                  ; credit - 4 n
        asl
        asl
        sta t0
        lda credit
        sec
        sbc t0
        sta credit
        lda credit+1
        sbc #0
        sta credit+1
        sec
        rts
.no     clc
        rts

; SbEarn: A, Y = an amount: onto credit, to CREDIT_MAX at most.
        SUBROUTINE
SbEarn  clc
        adc credit
        sta credit
        tya
        adc credit+1
        sta credit+1
        lda credit
        cmp #<(CREDIT_MAX+1)
        lda credit+1
        sbc #>(CREDIT_MAX+1)
        bcc .x
        lda #<CREDIT_MAX
        sta credit
        lda #>CREDIT_MAX
        sta credit+1
.x      rts

; SbPush: A = a step (signed), X = a port, Y = a good: its drift moves by
; it, within DRIFT_LIMIT either way.
        SUBROUTINE
SbPush  sta t0
        stx tcol
        txa
        asl
        adc tcol
        sta tcol
        tya
        clc
        adc tcol
        sta tcol                ; port * 3 + good
        ldy #0
        ldx #LEDGER
        SBPEEK
        clc
        adc t0
        bmi .neg
        cmp #DRIFT_LIMIT+1
        bcc .put
        lda #DRIFT_LIMIT
        bne .put
.neg    cmp #-DRIFT_LIMIT
        bcs .put
        lda #-DRIFT_LIMIT
.put    sta tlen
        ldx tcol
        ldy #0
        lda #LEDGER
        jmp SxPoke

; SbStep: A = a sector, X = another: the sector one step from the first
; toward the second, along the longer way, across on a tie (as the rules'
; StepToward). Uses pSL, pSH, tlen, t0.
        SUBROUTINE
SbStep  sta tlen
        txa
        and #7
        sta pSL
        lda tlen
        and #7
        sta t0
        lda pSL
        sec
        sbc t0
        sta pSL                 ; dx
        txa
        lsr
        lsr
        lsr
        sta pSH
        lda tlen
        lsr
        lsr
        lsr
        sta t0
        lda pSH
        sec
        sbc t0
        sta pSH                 ; dy
        ora pSL
        beq .same
        lda pSL
        bpl .ax
        eor #$FF
        clc
        adc #1
.ax     sta t0
        lda pSH
        bpl .ay
        eor #$FF
        clc
        adc #1
.ay     cmp t0
        beq .xw
        bcs .yw
.xw     lda pSL
        bmi .left
        inc tlen
        jmp .same
.left   dec tlen
        jmp .same
.yw     lda tlen
        ldx pSH
        bmi .up
        clc
        adc #8
        bne .y
.up     sec
        sbc #8
.y      sta tlen
.same   lda tlen
        rts


        SBTABLES Sx
        SBLIB Sx
