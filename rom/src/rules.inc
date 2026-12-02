; The rules: the seeded coin, a new game, and the world's turn, in the
; model's order (model/game.py). In their own slice, reached by FarCall from
; the rooms. The world's state beyond zero page is in the ledger, RAM bank
; 3 (main.asm), loaded into buf a piece at a time and stored back.
;
; A new game and a turn are each cut into stages, one a call, so each fits
; in a unit of the chart room's work: NewStep while over is $FF, TurnStep
; while tstage is not 0.

t1      = mb                    ; the kit's scratch, beside t0

; ------------------------------------------------------------------ the coin
; Rand8: steps the register 8 times and returns its new low byte in A.
; s' = (s >> 8) ^ T[s & $FF] (tools/map.py, rng_tables). Y is used; X kept.
        SUBROUTINE
Rand8   ldy rng
        lda rng+1
        eor RngLo,y
        sta rng
        lda RngHi,y
        sta rng+1
        lda rng
        rts

; Below: A = n (1 to 31): a coin b, and (b * n) >> 8 in A: the model's
; below(n). X is kept.
        SUBROUTINE
Below   sta t1
        jsr Rand8
        sta t0
        lda #0
        sta pDL                 ; the product's high byte
        lda #0
.a      clc
        adc t0
        bcc .n
        inc pDL
.n      dec t1
        bne .a
        lda pDL
        rts

; Chance: A = k. A coin; carry clear if it is under k (k times in 256),
; the model's chance(k). X is kept.
        SUBROUTINE
Chance  sta t1
        jsr Rand8
        cmp t1
        rts

; ------------------------------------------------------------------ the ledger
; LedLoad: A = an offset in the ledger, X = how many bytes: into buf.
; LedStore: the same, from buf back into the ledger. Both keep nothing.
        SUBROUTINE
LedLoad sta ckcsrc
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
LedStore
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
        lda #SL_RULES
        sta ckcs
        jmp CkCopy

; PortDist: X, Y = two ports. Returns the sectors between them in A.
        SUBROUTINE
PortDist
        lda PortX,x
        sec
        sbc PortX,y
        bcs .x
        eor #$FF
        adc #1
.x      sta t0
        lda PortY,x
        sec
        sbc PortY,y
        bcs .y
        eor #$FF
        adc #1
.y      clc
        adc t0
        rts

; ------------------------------------------------------------------ a new game
; NewStep: as Game(seed, level) deals one, a stage a call; nstep counts.
;   0      the ship's state; the first boards cleared in the ledger
;   1      the other boards and the hold cleared
;   2      the shortages cleared
;   3-11   port nstep-3's starting drift: a coin for each good it trades
;   12     the second lamp, the Wake, the patrol
;   13-21  port nstep-13's first job, as _post_jobs posts it
; Then nstep is 32, and the news slice's NewHist takes over.
        SUBROUTINE
NewStep lda nstep
        bne .on
        jmp .start
.on     cmp #1
        bne .n0
        jsr .ff
        lda #L_JOBS+24
        ldx #9*JOB_SIZE-24
        jsr LedStore
        lda #L_CARGO
        ldx #MAX_CARGO*JOB_SIZE
        jsr LedStore
        lda #L_SCARGO           ; Sable's too
        ldx #MAX_CARGO*JOB_SIZE
        jsr LedStore
        inc nstep
        rts
.n0     cmp #2
        bne .n1
        ldx #L_RELAMP           ; no shortages (9 bytes); and for the cards, 12
        lda #0
.z      sta buf,x
        dex
        bpl .z
        ldx #9
        lda #L_SHORT
        jsr LedStore
        lda #TRUST_START*%01010101   ; the cards: no flags, every crew member's
        sta buf+1               ; trust as it starts, nobody gone, no card
        ldx #L_RELAMP+1         ; shown, word of Sable, flags 8-15 (buf is 0 but for the trust)
        lda #L_EV
        jsr LedStore
        jsr SbNew
        inc nstep
        rts
.n1     cmp #12
        bcc .drift
        bne .jobs
        ; the lamps: Lantern Row and one other
        lda #N_LAMPS-1
        jsr Below
        tax
        lda #2
.l      dex
        bmi .lit
        asl
        bne .l
.lit    ora #1
        sta lamps
        lda #N_WAKE             ; the Wake and the patrol, into the ledger
        jsr Below
        tax
        lda WakeAt,x
        sta buf+5
        lda #BEAT_LEN-1
        jsr Below
        tax
        lda BeatAt,x
        sta buf                 ; on its beat, heading for the next place,
        inx                     ; forwards, not chasing, and cooling: it
        stx buf+1               ; leaves a new ship alone at first
        lda #1
        sta buf+2
        lda #0
        sta buf+3
        lda #COOL_TURNS
        sta buf+4
        lda #L_PATROL
        ldx #6
        jsr LedStore
        inc nstep
        rts
.jobs   sec
        sbc #13
        tax
        jsr JobStep
        inc nstep
        lda nstep
        cmp #22
        bne .x
        lda #32                 ; the news slice fills the history next
        sta nstep
.x      rts
.drift  sec                     ; port nstep - 3: below(19) - 9 for each good
        sbc #3                  ; it trades, 0 for the others
        sta tport
        asl
        adc tport               ; carry clear: port * 3
        sta pSH                 ; (Below uses t0)
        ldx #0
.d      txa
        clc
        adc pSH
        tay
        lda BasePrice,y
        beq .zero
        lda #2*DRIFT_LIMIT+1
        jsr Below
        sec
        sbc #DRIFT_LIMIT
.zero   sta buf,x
        inx
        cpx #3
        bne .d
        lda pSH
        ldx #3
        jsr LedStore
        inc nstep
        rts
.start  lda seed
        ora seed+1
        bne .s
        inc seed                ; zero would lock the register: the model uses 1
.s      lda seed
        sta rng
        lda seed+1
        sta rng+1
        lda #START_SEC
        sta ship
        lda #FUEL_START
        sta fuel
        lda #HULL_START
        sta hull
        lda #<CREDIT_START
        sta credit
        lda #>CREDIT_START
        sta credit+1
        ldx level
        lda LoanLo,x
        sta owed
        lda LoanHi,x
        sta owed+1
        lda #1
        sta turn
        lda #0
        sta docked
        sta dturn
        sta upg
        sta goods
        sta goods+1
        sta goods+2
        sta cargo
        jsr .ff                 ; every board and every slot in the hold empty
        lda #L_JOBS
        ldx #24
        jsr LedStore
        inc nstep
        rts
.ff     ldx #23
        lda #$FF
.f      sta buf,x
        dex
        bpl .f
        rts

; ------------------------------------------------------------------ a port's job board
; JobStep: X = a port. Its job expires if it can no longer be delivered in
; time; an empty board draws a coin to post one, and two more if it does
; (model/game.py, _post_jobs). The turn is the one still being played.
        SUBROUTINE
JobStep stx tport
        txa
        asl
        asl
        adc tport               ; port * 5
        adc #L_JOBS
        sta pSH                 ; the board's place in the ledger
        lda pSH
        ldx #JOB_SIZE
        jsr LedLoad
        ldy buf                 ; the destination
        bmi .empty
        ldx tport
        jsr PortDist
        clc
        adc turn
        cmp buf+4               ; turn + dist > due: it expires
        beq .x
        bcc .x                  ; still deliverable: no coin
        lda #$FF
        sta buf
.empty  lda #JOB_POST_CHANCE
        jsr Chance
        bcs .store
        lda #N_PORTS-1          ; a destination, never this port
        jsr Below
        cmp tport
        bcc .d
        adc #0                  ; carry set: one more
.d      sta buf
        lda #4
        jsr Below
        clc
        adc #2
        sta buf+1               ; units
        ldx tport
        ldy buf
        jsr PortDist
        sta t1                  ; dist
        asl
        adc turn                ; due = turn + 2 * dist + 4
        adc #4
        sta buf+4
        lda buf+1               ; pay = JOB_PAY * dist * (units + 4)
        clc
        adc #4
        tax
        lda #0
.m      clc
        adc t1                  ; dist * (units + 4): under 256
        dex
        bne .m
        sta buf+2
        lda #0
        sta buf+3
        ldx #JOB_PAY-1          ; times JOB_PAY: add it on JOB_PAY - 1 more times
        lda buf+2
        sta t1
.p      lda buf+2
        clc
        adc t1
        sta buf+2
        bcc .q
        inc buf+3
.q      dex
        bne .p
.store  lda pSH
        ldx #JOB_SIZE
        jmp LedStore
.x      rts

; ------------------------------------------------------------------ the world's turn
; TurnStep: one stage of the rest of the turn, after the player's action.
;   1     the patrol: no coins (news.inc, in its own slice)
;   2-4   the drift of ports 0-2, 3-5, 6-8: a coin for each price
;   5     shortages fade; a coin for a new one, and two more if it comes
;   6-14  port tstage-6's job board
;   15    the Wake, every WAKE_EVERY turns
;   16    interest, every INTEREST_EVERY turns
; Then tstage is 0 and the chart moves the turn on and checks the endings.
        SUBROUTINE
TurnStep
        lda tstage
        cmp #5
        bcc .drift
        bne .n5
        jmp Shortages
.n5     cmp #15
        bcs .late
        sbc #6-1                ; carry clear: tstage - 6
        tax
        jsr JobStep
        inc tstage
        rts
.late   bne .int
        jsr Wake
        inc tstage
        rts
.int    jsr Interest
        inc tstage              ; on to the news slice: the history
        rts
.drift  sbc #1                  ; carry clear: tstage - 2
        sta t0
        asl
        adc t0                  ; the first port of three
        sta tport
        asl
        adc tport               ; its first byte: port * 3
        sta t0
        ldx #9
        jsr LedLoad
        ldx #0
.g      txa
        clc
        adc t0
        tay
        lda BasePrice,y
        beq .ng
        jsr Rand8               ; keeps X
        and #3
        tay                     ; 0 down, 1 up, 2 back toward 0, 3 still
        beq .dn
        dey
        beq .up
        dey
        bne .ng
        lda buf,x               ; back toward the base price
        beq .ng
        bmi .up
.dn     lda buf,x
        cmp #256-DRIFT_LIMIT
        beq .ng
        dec buf,x
        jmp .ng
.up     lda buf,x
        cmp #DRIFT_LIMIT
        beq .ng
        inc buf,x
.ng     inx
        cpx #9
        bne .g
        lda t0
        ldx #9
        jsr LedStore
        inc tstage
        rts

; Shortages: each fades by SHORT_FALL; then a coin, and if it comes up,
; a port and a good. A new one starts only where none is and the port
; buys the good and does not make it.
        SUBROUTINE
Shortages
        lda #L_SHORT
        ldx #9
        jsr LedLoad
        ldx #8
.f      lda buf,x
        beq .n
        and #63
        sec
        sbc #SHORT_FALL
        beq .gone
        bcc .gone
        sta t0
        lda buf,x
        and #$C0
        ora t0
        bne .s
.gone   lda #0
.s      sta buf,x
.n      dex
        bpl .f
        lda #SHORT_CHANCE
        jsr Chance
        bcs .st
        lda #N_PORTS
        jsr Below
        sta tport
        lda #N_GOODS
        jsr Below
        sta t0
        ldx tport
        lda buf,x
        bne .st                 ; one already
        txa
        asl
        adc tport
        adc t0                  ; port * 3 + good
        tay
        lda CanShort,y
        beq .st
        lda t0
        lsr
        ror
        ror                     ; good * 64
        ora #SHORT_START
        sta buf,x
.st     lda #L_SHORT
        ldx #9
        jsr LedStore
        inc tstage
        rts

; Wake: every WAKE_EVERY turns a coin for a direction; it drifts that way
; unless that is off the map, a port or a lamp.
        SUBROUTINE
Wake    lda turn
.m      sec
        sbc #WAKE_EVERY
        beq .due
        bcs .m
        rts
.due    lda #L_WAKE
        ldx #1
        jsr LedLoad
        lda #4
        jsr Below
        tax                     ; 0 up, 1 down, 2 left, 3 right
        lda buf
        cpx #2
        bcs .lr
        cpx #0
        bne .down
        cmp #8                  ; up
        bcc .x
        sbc #8
        bcs .to
.down   cmp #56
        bcs .x
        adc #8
        bcc .to
.lr     tay
        and #7
        cpx #2
        bne .right
        cmp #0                  ; left
        beq .x
        dey
        tya
        bpl .to
.right  cmp #7
        beq .x
        iny
        tya
.to     tax
        lda Blocked,x
        bne .x
        stx buf
.x      lda #L_WAKE
        ldx #1
        jmp LedStore

; Interest: on a turn that is a multiple of INTEREST_EVERY, owed += owed // 50.
        SUBROUTINE
Interest
        lda turn
.m      sec
        sbc #INTEREST_EVERY
        beq .due
        bcs .m
        rts
.due    lda owed
        sta pSL
        lda owed+1
        sta pSH
        lda #0
        sta t0                  ; the quotient: under 256 while owed < 12,800
.d      lda pSL
        sec
        sbc #50
        tax
        lda pSH
        sbc #0
        bcc .add
        sta pSH
        stx pSL
        inc t0
        bne .d
.add    lda owed
        clc
        adc t0
        sta owed
        bcc .x
        inc owed+1
.x      rts

; ------------------------------------------------------------------ for the chart
; ChoirCoin: flying into the Choir, a coin: CHOIR_HULL off the hull
; CHOIR_HULL_CHANCE times in 256.
        SUBROUTINE
; SbCoin: Sable flew into the Choir: the same coin, on Sable's hull (its
; ship is in the game's fields: sable.inc); then Sable's turn ends.
SbCoin  lda #SB_OUT
        sta tstage
ChoirCoin
        lda #CHOIR_HULL_CHANCE
        jsr Chance
        bcs .x
        lda hull
        sec
        sbc #CHOIR_HULL
        bcs .h
        lda #0
.h      sta hull
.x      rts

; SbNew: Sable's ship as a new game deals it (model/sable.py, start): at
; Nobody's, docked, fuel and hull as the player's, richer, owing the loan.
        SUBROUTINE
SbNew   ldx #15
        lda #0
.z      sta buf,x
        dex
        bpl .z
        lda #SB_START_SEC
        sta buf
        sta buf+16              ; and for the history: Sable's sector,
        lda #1                  ; still owing
        sta buf+17
        sta buf+7               ; docked (the record lies as the ship fields:
                                ; ship to owed, then docked, dturn, goods, cargo, upg)
        lda #FUEL_START
        sta buf+1
        lda #HULL_START
        sta buf+2
        lda #<SB_START_CRED
        sta buf+3
        lda #>SB_START_CRED
        sta buf+4
        ldx level
        lda LoanLo,x
        sta buf+5
        lda LoanHi,x
        sta buf+6
        lda #$FF                ; no goal
        sta buf+14
        lda #L_SABLE
        ldx #16
        jsr LedStore
        ldx #1                  ; buf+16, 17 into L_SBSEC
.c      lda buf+16,x
        sta buf,x
        dex
        bpl .c
        lda #L_SBSEC
        ldx #2
        jmp LedStore

; ------------------------------------------------------------------ the patrol
; Patrol: the Ledger's cutter, as model/game.py's _patrol_turn. Cooling
; after an inspection, it leaves the ship alone; otherwise within 2 sectors
; of the ship it chases for CHASE_TURNS turns. Chasing, it steps toward the
; ship; else along its beat, turning at the ends. Ending on the ship's
; sector, not cooling, it fines the ship and cools. buf: the ledger's
; patrol record, sector, beat place, beat way, chase, cool.
        SUBROUTINE
Patrol  lda #L_PATROL
        ldx #5
        jsr LedLoad
        lda buf+4
        beq .warm
        dec buf+4
        jmp .move
.warm   lda buf
        ldx ship
        jsr RSecDist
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
        lda BeatAt,y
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
.head   ldx BeatAt,y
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
        jmp LedStore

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


; RSecDist: as news.inc's SecDist, in this slice. A, X = two sectors. Returns the sectors between them in A.
; Uses pSL, pSH.
        SUBROUTINE
RSecDist
        sta pSL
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

