; Sable's turn (M6; decisions 2 and 29; model/sable.py is the reference and
; this follows it decision for decision).
;
; The chart runs it as the turn's first stages, before the patrol:
;
;   tstage SB_START  Sable's ship is swapped into the game's ship fields
;                    (ship to owed, docked to upg), so the rules' own code
;                    sees Sable's ship: the Choir's coin hits Sable's hull
;   SB_RUN           a step a unit, by the state in buf (SB_SUB below)
;   SB_COIN          a flight into the Choir: the rules' ChoirCoin
;   SB_OUT           swapped back; then tstage 1, the patrol
;
; Sable sees prices as old as its own news, from its own sector: each port's
; delay from Sable, then each price as the history had it that many turns
; ago, kept in RAM bank SABB. Its jobs aboard are its own (L_SCARGO), and
; its goal (where it is going, and why) lies in the ledger with its ship.
; A port's actions here follow the port room's rules (port.inc); the test
; holds both to the model.

SABB            = 7             ; RAM bank: the prices as Sable knows them, good * 9 + port
SB_START        = 64            ; tstage
SB_RUN          = 65
SB_COIN         = 66            ; in the rules slice: SbCoin
SB_OUT          = 67
SB_RUN2         = 68            ; the second slice (sable_act.inc): choosing, acting

; buf while Sable's turn runs (the rules own buf in a turn; this is first)
SB_SUB          = buf+0         ; the step (SbSteps)
SB_N            = buf+1         ; actions this turn
SB_RET          = buf+2         ; the step to go back to after a plan
SB_BG           = buf+3         ; the plan's best so far: gain (2),
SB_BT           = buf+5         ; turns,
SB_BP           = buf+6         ; port ($FF: none yet),
SB_BW           = buf+7         ; and why
SB_GI           = buf+8         ; where the plan has got to
SB_DLY          = buf+9         ; 9: each port's delay from Sable
SB_GOAL         = buf+18        ; Sable's goal: a port, $FF none
SB_WHY          = buf+19        ; and why (WHY_ in sable_tables.inc)
SB_T            = buf+20        ; 4 of scratch

S_DELAY1        = 1             ; the steps
S_DELAY2        = 2
S_KNOW          = 3             ; the prices Sable knows, 2 ports a step (4, 5 unused)
S_CHOOSE        = 6
S_ACT           = 7
S_AFTER         = 8
S_MOVE          = 9
S_PLAN          = 10
S_TRADE         = 11            ; 11: the trade runs, 3 buyers a step
S_PLANNED       = 12
S_SELL          = 13            ; 13: selling what is aboard, 3 buyers a step

        include "sable_tables.inc"
        include "sable_lib.inc"

        SUBROUTINE
SableStep
        lda tstage
        cmp #SB_RUN
        beq .run
        bcs .out
        jsr SbSwap              ; SB_START
        lda #L_SABLE+14         ; the goal and why
        ldx #2
        ldy #SB_GOAL
        jsr SbLedLoad
        lda #0
        sta SB_N
        lda #S_DELAY1
        sta SB_SUB
        inc tstage
        rts
.out    jmp SbOut               ; SB_OUT: after the coin
.run    ldx SB_SUB
        cpx #S_CHOOSE           ; choosing and acting: the second slice
        bcc .here
        cpx #S_MOVE+1
        bcs .here
        lda #SB_RUN2
        sta tstage
        rts
.here   lda SbStepHi,x
        pha
        lda SbStepLo,x
        pha
        rts

SbStepLo .byte 0, <(SbDelay1-1), <(SbDelay2-1), <(SbKnow-1), <(SbKnow-1), <(SbKnow-1)
        .byte 0, 0, 0, 0, <(SbPlan-1)
        .byte <(SbTrade-1), <(SbPlanned-1), <(SbSellPlan-1)
SbStepHi .byte 0, >(SbDelay1-1), >(SbDelay2-1), >(SbKnow-1), >(SbKnow-1), >(SbKnow-1)
        .byte 0, 0, 0, 0, >(SbPlan-1)
        .byte >(SbTrade-1), >(SbPlanned-1), >(SbSellPlan-1)

; ------------------------------------------------------------------ the swap
; SbSwap: the game's ship fields and Sable's (ledger L_SABLE) change places.
; Uses buf 0-13.
        SUBROUTINE
SbSwap  lda #L_SABLE
        ldx #14
        ldy #buf
        jsr SbLedLoad
        lda #ship               ; the game's, into the ledger
        ldx #L_SABLE
        ldy #7
        jsr SbLedSave
        lda #docked
        ldx #L_SABLE+7
        ldy #7
        jsr SbLedSave
        ldx #6                  ; Sable's, into the game
.c      lda buf,x
        sta ship,x
        lda buf+7,x
        sta docked,x
        dex
        bpl .c
        rts

; SbOut: interest on Sable's loan when it is due, the goal back into the
; ledger, Sable's sector and whether it still owes where the history keeps
; them, the ship fields back; then the patrol.
        SUBROUTINE
SbOut   lda turn                ; interest on Sable's loan too, as on the player's:
.m      sec                     ; owed / 50 every INTEREST_EVERY turns. Nothing else
        sbc #INTEREST_EVERY     ; moves it between here and the world's turn.
        beq .i
        bcs .m
        bcc .g
.i      lda owed                ; owed / 50, by subtraction
        sta pDL
        lda owed+1
        sta pDL+1
        ldx #0
.d      lda pDL
        sec
        sbc #50
        sta pDL
        lda pDL+1
        sbc #0
        sta pDL+1
        bcc .a
        inx
        bne .d
.a      txa
        clc
        adc owed
        sta owed
        bcc .g
        inc owed+1
.g      lda #SB_GOAL
        ldx #L_SABLE+14
        ldy #2
        jsr SbLedSave
        lda ship
        sta buf
        lda owed
        ora owed+1
        beq .o
        lda #1
.o      sta buf+1
        lda #buf
        ldx #L_SBSEC
        ldy #2
        jsr SbLedSave
        jsr SbSwap
        lda #1
        sta tstage
        rts

; ------------------------------------------------------------------ what Sable knows
; SbDelay1, 2: each port's delay from Sable (model/game.py, delay): the
; distance, or through the lamps, the nearest lit lamp to the port, a turn,
; and the nearest lit lamp to Sable; at most MAX_DELAY.
        SUBROUTINE
SbDelay1
        lda ship
        jsr SbNearLamp
        sta SB_T                ; Sable's end of the lamp route
        ldx #0
        ldy #4
        jsr SbDelays
        inc SB_SUB
        rts
SbDelay2
        ldx #4
        ldy #9
        jsr SbDelays
        inc SB_SUB
        lda #0
        sta SB_GI               ; the ports done in SbKnow
        rts

SbDelays
        sty r1
.p      stx r0
        lda SbPortSec,x
        ldx ship
        jsr SbDist
        sta r2
        ldx r0
        lda SbPortSec,x
        jsr SbNearLamp
        sec                     ; + 1 + Sable's end
        adc SB_T
        cmp r2
        bcs .d
        sta r2
.d      lda r2
        cmp #MAX_DELAY
        bcc .s
        lda #MAX_DELAY
.s      ldx r0
        sta SB_DLY,x
        inx
        cpx r1
        bne .p
        rts

; SbNearLamp: A = a sector: the distance to the nearest lit lamp. (Lantern
; Row is always lit.) Keeps r0-r2.
        SUBROUTINE
SbNearLamp
        sta mb
        lda #$FF
        sta mw
        ldx #N_LAMPS-1
.l      lda lamps
        and SbBit,x
        beq .n
        stx mw+1
        lda SbLampSec,x
        ldx mb
        jsr SbDist
        ldx mw+1
        cmp mw
        bcs .n
        sta mw
.n      dex
        bpl .l
        lda mw
        rts

SbBit   .byte 1, 2, 4, 8

; SbKnow: 3 ports' prices as Sable knows them: from the history slot as old
; as the port's delay, (turn - 1 - delay) & 15. Into SABB at good * 9 + port.
        SUBROUTINE
SbKnow  lda SB_GI               ; two ports a step
        clc
        adc #2
        cmp #N_PORTS
        bcc .r
        lda #N_PORTS
.r      sta r1
.p      ldx SB_GI
        lda turn                ; the slot
        clc
        sbc SB_DLY,x
        and #15
        sta r2
        txa                     ; its offsets, port * 3 + good, and shortage
        asl
        adc SB_GI
        sta trow
        lda r2
        and #3
        lsr
        ror
        ror
        sta r0                  ; (slot & 3) * 64
        clc
        adc #L_SHORT
        adc SB_GI
        pha
        lda r2
        lsr
        lsr
        sta r2                  ; the page
        tay
        pla
        ldx #HIST
        jsr SbPeek
        sta tcol                ; the shortage as heard
        lda #0
        sta t0                  ; the good
.g      lda r0
        clc
        adc trow
        adc t0
        ldy r2
        ldx #HIST
        jsr SbPeek              ; the drift as heard
        ldx SB_GI
        ldy t0
        jsr SbPriceOf
        sta tlen
        lda t0                  ; into SABB at good * 9 + port
        asl
        asl
        asl
        adc t0
        adc SB_GI
        tax
        ldy #0
        lda #SABB
        jsr SbPoke
        inc t0
        lda t0
        cmp #3
        bne .g
        inc SB_GI
        lda SB_GI
        cmp r1
        bne .p
        cmp #N_PORTS
        bne .x
        lda #S_CHOOSE
        sta SB_SUB
        rts
.x      rts

; ------------------------------------------------------------------ choosing
SB_J            = buf+9         ; a job aboard, while Sable acts (the delays are done with)
SB_PORT         = buf+14        ; the port Sable is in, while it acts (and plans after)
SB_CAME         = buf+15        ; 1 if that is its goal
SB_SLOT         = buf+16        ; a slot of the jobs aboard (SbJob)
SB_HOW          = buf+17        ; how many delivered


; ------------------------------------------------------------------ planning
; SbPlan (model/sable.py, plan): deliver the jobs aboard; sell the goods
; aboard; fuel when low; pay when the purse covers the loan, or time is
; short; else the best trade run heard of.
        SUBROUTINE
SbPlan  jsr SbSoonest           ; a job aboard: the one due soonest
        bmi .goods
        tax
        lda #WHY_DELIVER
        jmp SbGoal
.goods  lda #0
        sta SB_GI
        lda #$FF
        sta SB_BP
        lda #S_SELL
        sta SB_SUB
        rts

; SbSellPlan: the goods aboard, a good at a time, a buyer a step: where they
; fetch most a turn, as known. SB_GI = good * 9 + buyer.
        SUBROUTINE
SbSellPlan
        lda SB_GI
        cmp #27
        bcc .on
        jmp SbPlan2             ; nothing to sell, or no buyer
.on     jsr SbDivNine           ; X = the good, Y = the buyer
        stx trow
        sty tcol
        lda goods,x
        bne .some
        lda SbNine+1,x          ; none aboard: the next good
        sta SB_GI
        rts
.some   lda #1
        sta mw+1                ; buyers this step
.b      ldx tcol
        ldy trow
        jsr SbKnown
        beq .nb
        sta pSL
        jsr SbPortHere
        cpx tcol
        beq .nb
        ldx trow                ; gain: price * units
        lda goods,x
        jsr SbMul8
        ldx tcol
        lda SbPortSec,x
        ldx ship
        jsr SbDist
        clc
        adc #1
        ldx tcol
        ldy #WHY_SELL
        jsr SbBetter
.nb     inc SB_GI
        inc tcol
        lda tcol
        cmp #N_PORTS
        beq .endg
        dec mw+1
        bne .b
        rts
.endg   lda SB_BP               ; this good's best buyer, if any
        bmi .r
        lda #WHY_SELL
        jmp SbFound
.r      rts

SbNine  .byte 0, 9, 18, 27

; SbPlan2: fuel when low, the loan, then the trade runs.
        SUBROUTINE
SbPlan2 lda fuel
        cmp #SB_FUEL_LOW
        bcs .owe
        jsr SbNearest
        txa
        ldx #WHY_FUEL
        jmp SbGoalX
.owe    lda owed
        ora owed+1
        beq .trade
        lda credit              ; credit - RESERVE >= owed?
        sec
        sbc #SB_RESERVE
        sta t0
        lda credit+1
        sbc #0
        bcc .late
        tax
        lda t0
        cmp owed
        txa
        sbc owed+1
        bcs .pay
.late   lda #<SB_RESERVE        ; or time short, and credit over the reserve
        cmp credit
        lda #>SB_RESERVE
        sbc credit+1
        bcs .trade
        lda SbPortSec+COUNTING_HOUSE
        ldx ship
        jsr SbDist
        sec                     ; turn + dist + 1 >= LOAN_TURNS
        adc turn
        cmp #LOAN_TURNS
        bcc .trade
.pay    lda #COUNTING_HOUSE
        ldx #WHY_PAY
        jmp SbGoalX
.trade  lda #$FF
        sta SB_BP
        lda #0
        sta SB_GI
        lda #S_TRADE
        sta SB_SUB
        rts

; SbTrade: the trade runs as heard, a step at a time: buy where a good is
; made, sell where it pays more, by what the run pays a turn. SB_GI = run *
; 10 + k: k 0 works the run out (its price, the trip there, how many units),
; k 1-9 weigh buyer k - 1.
SB_PA           = buf+9         ; the run's price where it is made, as known
SB_TRIP         = buf+10        ; the trip there
SB_UNITS        = buf+11        ; how many it can buy
SB_CP           = buf+12        ; SbBetter: the candidate's port
SB_CW           = buf+13        ; and why
        SUBROUTINE
SbTrade lda SB_GI
        cmp #N_SELLS*10
        bcc .on
        lda #S_PLANNED
        sta SB_SUB
        rts
.on     ldx #0                  ; X = the run, Y = k
.d      cmp #10
        bcc .dd
        sbc #10
        inx
        bne .d
.dd     tay
        stx trow
        bne .buyer
        lda SbSellG,x           ; k = 0: the price where it is made, as known
        tay
        lda SbSellP,x
        tax
        jsr SbKnown
        sta SB_PA
        beq .skip
        lda credit              ; cash = credit - RESERVE, at least that price
        sec
        sbc #SB_RESERVE
        sta pDL
        lda credit+1
        sbc #0
        sta pDL+1
        bcc .skip
        bne .reach
        lda pDL
        cmp SB_PA
        bcc .skip
.reach  ldx trow                ; within reach on the fuel aboard
        ldy SbSellP,x
        lda SbPortSec,y
        ldx ship
        jsr SbDist
        sta SB_TRIP
        cmp fuel
        beq .units
        bcs .skip
.units  jsr SbRoom              ; units: min(room, cash / price)
        sta mw
        ldx #0
.u      cpx mw
        beq .ud
        lda pDL
        sec
        sbc SB_PA
        sta pDL
        lda pDL+1
        sbc #0
        sta pDL+1
        bcc .ud
        inx
        bne .u
.ud     stx SB_UNITS
        inc SB_GI
        rts
.skip   ldx trow                ; the whole run: on to the next
        lda SbTen+1,x
        sta SB_GI
        rts
.buyer  dey                     ; the buyer: its price, over the run's
        sty tcol
        ldx trow
        lda SbSellG,x
        tay
        ldx tcol
        jsr SbKnown
        sec
        sbc SB_PA
        beq .nb
        bcc .nb
        sta pSL                 ; gain: units * (pb - pa)
        lda SB_UNITS
        jsr SbMul8
        ldx tcol                ; turns: there, on to the buyer, and 2
        lda SbPortSec,x
        pha
        ldx trow
        ldy SbSellP,x
        ldx SbPortSec,y
        pla
        jsr SbDist
        sec
        adc SB_TRIP
        adc #1
        pha
        ldx trow
        lda SbSellP,x
        tax
        pla
        ldy #WHY_BUY
        jsr SbBetter
.nb     inc SB_GI
        rts

SbTen   .byte 0, 10, 20, 30

; SbPlanned: the best run, or no goal.
        SUBROUTINE
SbPlanned
        lda SB_BP
        bmi .none
        lda SB_BW
        jmp SbFound
.none   lda #$FF
        sta SB_GOAL
        lda SB_RET
        sta SB_SUB
        rts

; SbFound: A = why: the goal is the best's port. SbGoal: X = port, A = why.
; SbGoalX: A = port, X = why. Then back to the step that asked.
        SUBROUTINE
SbFound ldx SB_BP
SbGoal  stx SB_GOAL
        sta SB_WHY
        lda SB_RET
        sta SB_SUB
        rts
SbGoalX sta SB_GOAL
        stx SB_WHY
        lda SB_RET
        sta SB_SUB
        rts

; SbBetter: a candidate: gain in pDL (16 bits), turns in A, port in X, why
; in Y. Kept if it pays more a turn than the best so far: gain * best's
; turns over best's gain * turns (model/sable.py, better). Keeps r0-r2,
; trow, tcol, mw+1.
        SUBROUTINE
SbBetter
        stx SB_CP
        sty SB_CW
        sta tlen
        lda SB_BP
        bmi .take
        lda pDL                 ; gain * best turns, into SB_T
        sta pSL
        lda pDL+1
        sta pSL+1
        lda SB_BT
        jsr SbMul16
        lda pSH
        sta SB_T
        lda pSH+1
        sta SB_T+1
        lda mw
        sta SB_T+2
        lda SB_BG               ; best gain * turns
        sta pSL
        lda SB_BG+1
        sta pSL+1
        lda tlen
        jsr SbMul16
        lda pSH                 ; the second at least the first: keep the best
        cmp SB_T
        lda pSH+1
        sbc SB_T+1
        lda mw
        sbc SB_T+2
        bcs .x
.take   lda pDL
        sta SB_BG
        lda pDL+1
        sta SB_BG+1
        lda tlen
        sta SB_BT
        lda SB_CP
        sta SB_BP
        lda SB_CW
        sta SB_BW
.x      rts

; ------------------------------------------------------------------ a port's actions
; Each: carry set if it acted (a free action), clear if it could not. The
; port is SB_PORT. As the port room does them (port.inc), and the model.

; SbSoonest: A = the port of the job aboard due soonest (on a tie, the
; lower port), or $FF.
        SUBROUTINE
SbSoonest
        lda #$FF
        sta SB_T                ; its due
        sta SB_T+1              ; its port
        ldx #0
.j      jsr SbJob
        lda SB_J
        cmp #$FF
        beq .n
        lda SB_J+4
        cmp SB_T
        bcc .take
        bne .n
        lda SB_J
        cmp SB_T+1
        bcs .n
.take   lda SB_J+4
        sta SB_T
        lda SB_J
        sta SB_T+1
.n      ldx SB_SLOT
        inx
        cpx #MAX_CARGO
        bne .j
        lda SB_T+1
        rts

        SBTABLES Sb
        SBLIB Sb
