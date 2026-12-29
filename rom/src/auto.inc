; Multi-sector course plotting / autopilot (decisions 31).
;
; State lives in RAM bank SNDB (bank 7) at AUTO_POS (2 bytes), costing no
; zero-page or fixed-slice bytes:
;   AUTO_POS+0: destination sector (0..63), or $FF when idle
;   AUTO_POS+1: frames remaining before the next hop (AUTO_DELAY)
;
; Reached from the chart room by FarCall. Returns values in X and Y (FarCall
; clobbers A on return). Never touches buf.

; AutoClear: cancel any active course.
        SUBROUTINE
AutoClear
        lda #$FF
        sta r0
        lda #0
        sta r1
        jmp AuSave

; AutoCancelIf: if a course is active and the ship has not yet arrived,
; cancel it and return Y = 1. Otherwise ensure it is cleared and return Y = 0.
        SUBROUTINE
AutoCancelIf
        jsr AuLoad
        lda r0
        cmp #$FF
        beq .no
        cmp ship
        beq .arr
        jsr AutoClear
        ldy #1
        rts
.arr    jsr AutoClear
.no     ldy #0
        rts

; AutoStart: fire on a distant sector (cursor). Compute the first step toward
; cursor; if fuel covers it, store (cursor, AUTO_DELAY) and return Y = next
; step, X = 0. Otherwise leave idle and return Y = $FF, X = MSG_FUEL.
        SUBROUTINE
AutoStart
        lda cursor
        sta r0
        jsr AuStep              ; A = next step
        tay
        lda AuChoir,y
        beq .one
        lda #CHOIR_FUEL
        bne .chk
.one    lda #1
.chk    cmp fuel
        beq .ok
        bcc .ok
        ldy #$FF
        ldx #MSG_FUEL
        rts
.ok     sty r2                  ; save next step across AuSave
        lda cursor
        sta r0
        lda #AUTO_DELAY
        sta r1
        jsr AuSave
        ldy r2
        ldx #0
        rts

; AutoTick: called once per frame when the chart is idle and settled.
; Returns:
;   Y = next sector to fly to (0..63), X = 0   -> take next hop
;   Y = $FF, X = MSG_* (non-zero)              -> stopped with message X
;   Y = $FF, X = 0                             -> idle, waiting, or arrived
        SUBROUTINE
AutoTick
        jsr AuLoad
        lda r0
        cmp #$FF
        bne .on
        ldy #$FF
        ldx #0
        rts
.on     ; Check if patrol just inspected and fined the ship on the turn
        ; that ended: L_PATROL[0] == ship and L_PATROL[4] == COOL_TURNS.
        lda #L_PATROL
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #pSL
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #5
        sta ckcn
        lda #LEDGER
        sta ckcb
        jsr RamLoad
        lda pSL                 ; patrol sector
        cmp ship
        bne .arr
        lda pDL                 ; patrol cool (offset 4 from pSL)
        cmp #COOL_TURNS
        bne .arr
        jsr AutoClear
        ldy #$FF
        ldx #MSG_PATROL
        rts
.arr    lda r0                  ; arrived?
        cmp ship
        bne .wait
        jsr AutoClear
        ldy #$FF
        ldx #0
        rts
.wait   lda r1                  ; visual pause between hops
        beq .hop
        dec r1
        jsr AuSave
        ldy #$FF
        ldx #0
        rts
.hop    jsr AuStep              ; A = next step toward r0
        tay
        lda AuChoir,y
        beq .c1
        lda #CHOIR_FUEL
        bne .fc
.c1     lda #1
.fc     cmp fuel
        beq .low
        bcc .low
        jsr AutoClear           ; not enough fuel for this hop
        ldy #$FF
        ldx #MSG_FUEL
        rts
.low    cpy r0                  ; allow final hop even at low fuel
        beq .go
        lda fuel
        cmp #LOW_FUEL_STOP+1
        bcs .go
        jsr AutoClear
        ldy #$FF
        ldx #MSG_LOWFUEL
        rts
.go     sty r2
        lda #AUTO_DELAY
        sta r1
        jsr AuSave
        ldy r2
        ldx #0
        rts

; AuStep: shortest-path next sector from ship toward r0 (model/game.py,
; course_step). Skirts the Choir when an equal-length clear step exists;
; otherwise takes the longer axis (X on a tie). Returns sector in A.
; Preserves r0, r1. Uses t0, mb, pSL, pSH, pDL, pDH.
        SUBROUTINE
AuStep  lda r0
        and #7
        sta t0
        lda ship
        and #7
        sta mb
        lda t0
        sec
        sbc mb
        beq .dx0
        bpl .dxp
        eor #$FF                ; dx < 0
        clc
        adc #1
        sta pSL                 ; |dx|
        ldx ship
        dex
        stx pDL                 ; cand_x = ship - 1
        jmp .dy
.dxp    sta pSL                 ; |dx|
        ldx ship
        inx
        stx pDL                 ; cand_x = ship + 1
        jmp .dy
.dx0    sta pSL                 ; |dx| = 0
        lda #$FF
        sta pDL
.dy     lda r0
        lsr
        lsr
        lsr
        sta t0
        lda ship
        lsr
        lsr
        lsr
        sta mb
        lda t0
        sec
        sbc mb
        beq .dy0
        bpl .dyp
        eor #$FF                ; dy < 0
        clc
        adc #1
        sta pSH                 ; |dy|
        lda ship
        sec
        sbc #8
        sta pDH                 ; cand_y = ship - 8
        jmp .pick
.dyp    sta pSH                 ; |dy|
        lda ship
        clc
        adc #8
        sta pDH                 ; cand_y = ship + 8
        jmp .pick
.dy0    sta pSH                 ; |dy| = 0
        lda #$FF
        sta pDH
.pick   lda pSL                 ; |dx| == 0?
        bne .chk_y
        lda pSH
        bne .use_y
        lda ship                ; already there
        rts
.chk_y  lda pSH                 ; |dy| == 0?
        beq .use_x
        ; Both X and Y candidates exist: prefer clear over Choir.
        ldx pDL
        ldy pDH
        lda AuChoir,x
        cmp AuChoir,y
        beq .axis               ; both clear or both Choir
        bne .choir
.choir  cmp #0
        bne .use_y              ; cand_x is Choir -> take cand_y
        beq .use_x              ; cand_y is Choir -> take cand_x
.axis   lda pSH                 ; |dy| > |dx| -> Y, else X
        cmp pSL
        beq .use_x
        bcs .use_y
.use_x  lda pDL
        rts
.use_y  lda pDH
        rts

; AuLoad: load AUTO_POS (2 bytes) from SNDB into r0, r1.
        SUBROUTINE
AuLoad  lda #AUTO_POS
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #r0
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #2
        sta ckcn
        lda #SNDB
        sta ckcb
        jmp RamLoad

; AuSave: store r0, r1 into AUTO_POS (2 bytes) in SNDB.
        SUBROUTINE
AuSave  lda #r0
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+AUTO_POS)
        sta ckcdst
        lda #>($F400+AUTO_POS)
        sta ckcdst+1
        lda #2
        sta ckcn
        lda #SNDB
        sta ckcb
        lda #SL_AUTO
        sta ckcs
        jmp CkCopy

        include "map_auto.inc"
