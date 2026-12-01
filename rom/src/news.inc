; The news: the patrol, and (to come) the history of the last 16 turns,
; how old each sector's news is, and the reports. In its own slice,
; reached by FarCall from the chart.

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

