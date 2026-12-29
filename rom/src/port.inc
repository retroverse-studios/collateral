; The port: what a docked ship can do (spec, "The port"; decisions 15).
; Docking took the turn; everything here is free, as many times as the
; player likes, until LEAVE.
;
; The screen is the kit's picture and its two text lines: the port and the
; loan, the gauges and the turn, then one line for each item. Up and down
; choose an item. Left and right change its amount, which starts at the
; useful one (decisions 19): sell all of a good aboard, buy as much as fits
; and can be paid for, fill the tank, mend the hull. Fire does it.
;
; Jobs for this port are delivered on arrival, as the model's "deliver".

IT_FUEL         = 3             ; items 0-2 are the goods
IT_REPAIR       = 4
IT_PAY          = 5
IT_UPG          = 6
IT_JOB          = 7
IT_LEAVE        = 8
IT_LOG          = 9             ; the ship's log, at the Counting House (decisions N)
P_LINES         = 10            ; lines 0-7 in the picture, 8 and 9 the kit's
PSTART_TICKS    = 40
PBUILD_TICKS    = 42            ; 39.8 measured

        SUBROUTINE
PortInit
        lda picture             ; the chart forces flicker: the player's choice back
        and #1
        sta flicker
        lda #$FF                ; the first unit of the work sets the room up
        sta psel
        lda #0
        sta plines
        sta plines+1
        sta phalf
        sta pbuilt
        rts

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
PortWork
        tax
        beq .t                  ; the sound: a frame of it, in the second
        ldy #$FF                ; spell, as fire in the first may start one
        jsr Snd
        ldx #1
.t      lda psel
        cmp #$FF
        bne .in
        TIME_LEFT PSTART_TICKS
        bcc .out
        jmp PStart
.in     txa
        bne .text
        jsr PInput
.text   lda plines
        ora plines+1
        beq .out
        lda pbuilt
        bne .draw
        TIME_LEFT PBUILD_TICKS
        bcc .out
        jsr PBuild
        jmp .text
.draw   TIME_LEFT TEXT_TICKS+2
        bcc .out
        jsr PDraw
        jmp .text
.out    rts

; PStart: which port; its prices, shortage and board from the ledger; the
; jobs for here delivered; the items.
        SUBROUTINE
PStart  ldx #N_PORTS-1
        lda ship
.f      cmp PSec,x
        beq .got
        dex
        bne .f
.got    stx pport
        txa                     ; the drift: L_OFFS + port * 3
        asl
        adc pport
        ldx #3
        ldy #poffs
        jsr PLoad
        lda #L_SHORT
        clc
        adc pport
        ldx #1
        ldy #pshort
        jsr PLoad
        lda pport               ; the board: L_JOBS + port * 5
        asl
        asl
        adc pport
        adc #L_JOBS
        ldx #JOB_SIZE
        ldy #pjob
        jsr PLoad
        ; deliver: every job aboard for here goes; those in time pay
        lda #L_CARGO
        ldx #MAX_CARGO*JOB_SIZE
        ldy #buf
        jsr PLoad
        ldx #0
.c      lda buf,x
        cmp pport
        bne .nc
        lda cargo
        sec
        sbc buf+1,x
        sta cargo
        lda #$FF
        sta buf,x
        lda turn
        cmp buf+4,x
        beq .pay
        bcs .nc                 ; too late: no pay
.pay    lda buf+2,x
        ldy buf+3,x
        jsr PEarn
.nc     txa
        clc
        adc #JOB_SIZE
        tax
        cpx #MAX_CARGO*JOB_SIZE
        bne .c
        lda #L_CARGO
        ldx #MAX_CARGO*JOB_SIZE
        ldy #buf
        jsr PStore
        ; the items: the goods it trades, fuel, repairs, then the bank's,
        ; the Yard's and the board's, then LEAVE
        lda pport
        asl
        adc pport
        tay
        ldx #0
        stx t0                  ; the good
.g      lda PBase,y
        beq .ng
        lda t0
        sta pitem,x
        inx
.ng     iny
        inc t0
        lda t0
        cmp #3
        bne .g
        lda #IT_FUEL
        sta pitem,x
        inx
        lda #IT_REPAIR
        sta pitem,x
        inx
        lda pport
        cmp #COUNTING_HOUSE
        bne .y
        lda #IT_PAY
        sta pitem,x
        inx
.y      lda pport
        cmp #YARD
        bne .j
        lda #IT_UPG
        sta pitem,x
        inx
.j      lda pjob
        bmi .lg
        lda #IT_JOB
        sta pitem,x
        inx
.lg     lda pport
        cmp #COUNTING_HOUSE
        bne .l
        lda #IT_LOG
        sta pitem,x
        inx
.l      lda #IT_LEAVE
        sta pitem,x
        lda #0
        sta psel
        jsr PDefault
        jmp PAll

; ------------------------------------------------------------------ input
        SUBROUTINE
PInput  lda btnNew
        lsr                     ; RESET: back to the title
        bcc .r
        lda #0
        sta nextroom
        rts
.r      lda joyNew
        and #$30
        beq .lr
        ldx psel
        and #$10
        bne .up
        lda pitem,x             ; down, unless on LEAVE, the last
        cmp #IT_LEAVE
        beq .lr
        inx
        bne .mv
.up     dex
        bmi .lr
.mv     lda psel
        jsr PMark
        stx psel
        txa
        jsr PMark
        jsr PDefault
.lr     lda joyNew
        and #$C0
        beq .f
        and #$40                ; left: less
        beq .rt
        lda #$FF
        bne .adj
.rt     lda #1
.adj    jsr PAdjust
        lda psel
        jsr PMark
.f      lda btnNew
        bpl .x
        jmp PDo
.x      rts

; PMark: A = an item. Its line is to be drawn again. X is kept.
        SUBROUTINE
PMark   clc
        adc #2
        cmp #8
        bcs .hi
        tay
        lda PBit,y
        ora plines
        sta plines
        rts
.hi     and #7
        tay
        lda PBit,y
        ora plines+1
        sta plines+1
        rts

PBit    .byte 1, 2, 4, 8, 16, 32, 64, 128

; PAll: every line to be drawn again, from the first.
        SUBROUTINE
PAll    lda #$FF
        sta plines
        lda #3
        sta plines+1
        lda #0
        sta phalf
        sta pbuilt
        rts

; ------------------------------------------------------------------ amounts
; PDefault: the chosen item's amount, the useful one.
        SUBROUTINE
PDefault
        ldx psel
        lda pitem,x
        cmp #3
        bcs .other
        tax                     ; a good: sell all aboard, else buy all
        lda goods,x
        beq .buy
        eor #$FF
        clc
        adc #1
        bne .s
.buy    jsr PBuyMax
.s      sta pamt
        rts
.other  cmp #IT_FUEL
        bne .rep
        jsr PFuelMax
        jmp .s
.rep    cmp #IT_REPAIR
        bne .upg
        jsr PRepMax
        jmp .s
.upg    cmp #IT_UPG
        bne .none
        lda upg                 ; the first not bought
        and #1
        jmp .s
.none   lda #0                  ; pay, the job, leave: no amount
        beq .s

; PAdjust: A = +1 or -1 ($FF), onto the chosen item's amount, within reason.
        SUBROUTINE
PAdjust sta mw                  ; the step
        ldx psel
        lda pitem,x
        cmp #IT_UPG
        bne .n
        lda pamt
        eor #1
        sta pamt
        rts
.n      cmp #3
        bcs .count
        tax                     ; a good: from -aboard to +what can be bought
        lda goods,x
        eor #$FF
        clc
        adc #1
        sta pDH                 ; the least
        jsr PBuyMax
        jmp .lim
.count  cmp #IT_FUEL
        bne .r
        lda #0
        sta pDH
        jsr PFuelMax
        jmp .lim
.r      cmp #IT_REPAIR
        bne .x
        lda #0
        sta pDH
        jsr PRepMax
.lim    sta mw+1                ; the most
        lda pamt
        clc
        adc mw
        tax                     ; the new amount, -30 to 30: no overflow
        sec
        sbc pDH
        bmi .x                  ; under the least
        stx t0
        lda mw+1
        sec
        sbc t0
        bmi .x                  ; over the most
        stx pamt
.x      rts

; PBuyMax: X = a good. How many the ship can buy here: none unless the port
; sells it; else as many as fit and as can be paid for.
        SUBROUTINE
PBuyMax stx t0
        lda pport
        asl
        adc pport
        adc t0
        tay
        lda PSells,y
        beq .x
        jsr PRoom
        tay
        ldx t0
        jsr PPrice
        jmp PCanBuy
.x      lda #0
        rts

PFuelMax
        lda #FUEL_MAX
        ldx upg
        cpx #2
        bcc .f
        lda #FUEL_MAX+TANK_UP
.f      sec
        sbc fuel
        tay
        lda #FUEL_PRICE
        jmp PCanBuy

PRepMax lda #HULL_MAX
        sec
        sbc hull
        tay
        lda #REPAIR_PRICE
        ; fall into PCanBuy

; PCanBuy: A = a unit's price, Y = the most wanted. Returns in A how many
; of those the credit pays for. Uses pSL, pSH, pDL.
        SUBROUTINE
PCanBuy sta pDL
        sty mb
        lda #0
        sta pSL
        sta pSH
        tax
.l      cpx mb
        beq .x
        lda pSL
        clc
        adc pDL
        sta pSL
        lda pSH
        adc #0
        sta pSH
        cmp credit+1            ; the running cost over the credit?
        bcc .ok
        bne .x
        lda pSL
        cmp credit
        beq .ok
        bcs .x
.ok     inx
        bne .l
.x      txa
        rts

; PRoom: A = room in the hold.
        SUBROUTINE
PRoom   lda #HOLD_MAX
        ldx upg
        txa
        lsr
        lda #HOLD_MAX
        bcc .h
        lda #HOLD_MAX+HOLD_UP
.h      sec
        sbc goods
        sec
        sbc goods+1
        sec
        sbc goods+2
        sec
        sbc cargo
        rts

; PPrice: X = a good. A = its price here: base + drift, and the shortage's
; extra if it is for this good. X and Y are kept; uses r0-r2, which only
; the kit's text uses.
        SUBROUTINE
PPrice  sty r2
        stx r0
        lda pport
        asl
        adc pport
        adc r0
        tay
        lda PBase,y
        clc
        adc poffs,x
        sta r1
        lda pshort
        beq .x
        and #$C0
        asl
        rol
        rol                     ; the shortage's good
        cmp r0
        bne .x
        lda pshort
        and #63
        clc
        adc r1
        sta r1
.x      lda r1
        ldy r2
        rts

; PEarn: credit += A (low), Y (high), no more than CREDIT_MAX. X is kept.
        SUBROUTINE
PEarn   clc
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

; PSpend: credit -= A (low), Y (high). The caller has made sure it can.
        SUBROUTINE
PSpend  sta t0
        lda credit
        sec
        sbc t0
        sta credit
        sty t0
        lda credit+1
        sbc t0
        sta credit+1
        rts

; PTimes: A = n, X = a good: n * its price in A (low), Y (high).
        SUBROUTINE
PTimes  sta mw
        jsr PPrice
        sta mw+1
        lda #0
        sta pSL
        sta pSH
        ldx mw
        beq .x
.l      lda pSL
        clc
        adc mw+1
        sta pSL
        bcc .n
        inc pSH
.n      dex
        bne .l
.x      lda pSL
        ldy pSH
        rts

; ------------------------------------------------------------------ doing it
; PDo: the chosen item, with its amount. Then the endings, as the model
; checks them after a free action: paid, or stranded.
        SUBROUTINE
PDo     ldx psel
        lda pitem,x
        cmp #3
        bcs .other
        jsr PTrade              ; A = the good
        jmp .after
.other  cmp #IT_LEAVE
        bne .log
        lda #ROOM_CHART
        sta nextroom
        rts
.log    cmp #IT_LOG
        bne .o2
        lda cargo               ; the code: not with jobs aboard
        bne .lx
        lda #1
        sta pamt
        lda psel
        jmp PMark
.lx     rts
.o2     cmp #IT_FUEL
        bne .o3
        lda pamt
        beq .after
        clc
        adc fuel
        sta fuel
        lda pamt
        asl
        asl                     ; FUEL_PRICE = 4
        ldy #0
        jsr PSpend
        jmp .after
.o3     cmp #IT_REPAIR
        bne .o4
        lda pamt
        beq .after
        clc
        adc hull
        sta hull
        lda pamt                ; REPAIR_PRICE = 10: 8n + 2n
        asl
        sta t1
        asl
        asl
        clc
        adc t1
        ldy #0
        jsr PSpend
        jmp .after
.o4     cmp #IT_PAY
        bne .o5
        jsr PPay
        jmp .after
.o5     cmp #IT_UPG
        bne .o6
        jsr PUpgrade
        jmp .after
.o6     jsr PTake
.after  ldy #SND_CASH
        jsr Snd
        lda owed
        ora owed+1
        bne .str
        lda #END_PAID
        bne .end
.str    FAR Stranded, SL_EVENTS
        tya                     ; FarCall gives back Y, not A
        beq .go
        lda #END_STRANDED
.end    sta over
        lda #ROOM_CARD          ; the ending's screen
        sta nextroom
        rts
.go     jsr PDefault
        jmp PAll

; PTrade: A = a good. Buy pamt of it (pamt > 0), or sell -pamt (pamt < 0).
; The price moves a step for every TRADE_PUSH units; selling into a
; shortage of it eases the shortage. The good is kept in pDH.
        SUBROUTINE
PTrade  sta pDH
        lda pamt
        beq .x
        bmi .sell
        ldx pDH
        jsr PTimes              ; the cost, at the price before the push
        jsr PSpend
        ldx pDH
        lda goods,x
        clc
        adc pamt
        sta goods,x
        lda pamt
        lsr
        lsr
        clc
        adc poffs,x
        cmp #DRIFT_LIMIT+1
        bmi .bok
        lda #DRIFT_LIMIT
.bok    sta poffs,x
        jmp PSaveP
.sell   eor #$FF
        clc
        adc #1
        sta pamt                ; now the units sold
        ldx pDH
        jsr PTimes
        jsr PEarn
        ldx pDH
        lda goods,x
        sec
        sbc pamt
        sta goods,x
        lda pamt
        lsr
        lsr
        sta t0
        lda poffs,x
        sec
        sbc t0
        cmp #256-DRIFT_LIMIT
        bpl .sok
        lda #256-DRIFT_LIMIT
.sok    sta poffs,x
        lda pshort              ; a shortage of this good eases
        beq PSaveP
        and #$C0
        asl
        rol
        rol
        cmp pDH
        bne PSaveP
        lda pamt
        asl                     ; SHORT_FILL = 2
        sta t0
        lda pshort
        and #63
        sec
        sbc t0
        beq .gone
        bcc .gone
        sta t0
        lda pshort
        and #$C0
        ora t0
        bne .ss
.gone   lda #0
.ss     sta pshort
        jmp PSaveP
.x      rts

; PSaveP: the port's drift and shortage back into the ledger.
PSaveP  lda pport
        asl
        adc pport
        ldx #3
        ldy #poffs
        jsr PStore
        lda #L_SHORT
        clc
        adc pport
        ldx #1
        ldy #pshort
        jmp PStore

; PPay: as much of the loan as the credit covers.
        SUBROUTINE
PPay    lda credit              ; n = min(credit, owed), in pSL, pSH
        cmp owed
        lda credit+1
        sbc owed+1
        bcc .c
        lda owed
        ldy owed+1
        jmp .n
.c      lda credit
        ldy credit+1
.n      sta pSL
        sty pSH
        ora pSH
        beq .x
        lda pSL
        jsr PSpend
        lda owed
        sec
        sbc pSL
        sta owed
        lda owed+1
        sbc pSH
        sta owed+1
.x      rts

; PUpgrade: pamt 0 the bigger hold, 1 the bigger tank, if not bought and
; the credit covers it.
        SUBROUTINE
PUpgrade
        ldx pamt
        lda UpBit,x
        and upg
        bne .x
        lda credit+1
        cmp #>HOLD_UP_PRICE     ; both cost the same (checked below)
        bcc .x
        bne .ok
        lda credit
        cmp #<HOLD_UP_PRICE
        bcc .x
.ok     lda UpBit,x
        ora upg
        sta upg
        lda #<HOLD_UP_PRICE
        ldy #>HOLD_UP_PRICE
        jmp PSpend
.x      rts

UpBit   .byte 1, 2
        IF HOLD_UP_PRICE != TANK_UP_PRICE
            ECHO "PUpgrade assumes the hold and the tank cost the same"
            ERR
        ENDIF

; PTake: the board's job into a free slot of the hold, if it fits.
        SUBROUTINE
PTake   lda pjob
        bmi .x
        jsr PRoom
        cmp pjob+1
        bcc .x
        lda #L_CARGO
        ldx #MAX_CARGO*JOB_SIZE
        ldy #buf
        jsr PLoad
        ldx #0
.f      lda buf,x
        bmi .slot
        txa
        clc
        adc #JOB_SIZE
        tax
        cpx #MAX_CARGO*JOB_SIZE
        bne .f
.x      rts                     ; no free slot
.slot   ldy #0
.c      lda pjob,y
        sta buf,x
        inx
        iny
        cpy #JOB_SIZE
        bne .c
        lda cargo
        clc
        adc pjob+1
        sta cargo
        lda #$FF
        sta pjob
        lda #L_CARGO
        ldx #MAX_CARGO*JOB_SIZE
        ldy #buf
        jsr PStore
        lda pport
        asl
        asl
        adc pport
        adc #L_JOBS
        ldx #JOB_SIZE
        ldy #pjob
        jmp PStore

; ------------------------------------------------------------------ the ledger
; PLoad: A = a ledger offset, X = how many, Y = a zero page address: load.
; PStore: the same, the other way.
        SUBROUTINE
PLoad   sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        sty ckcdst
        lda #0
        sta ckcdst+1
        stx ckcn
        lda #LEDGER
        sta ckcb
        jmp RamLoad

        SUBROUTINE
PStore  sta ckcdst
        lda #>$F400
        sta ckcdst+1
        sty ckcsrc
        lda #0
        sta ckcsrc+1
        stx ckcn
        lda #LEDGER
        sta ckcb
        lda #SL_PORT
        sta ckcs
        jmp CkCopy

; ------------------------------------------------------------------ the screen
; PBuild: the lowest dirty line, built into buf by the words' slice.
        SUBROUTINE
PBuild  jsr PLow
        stx t0
        txa                     ; the log's line, chosen and fired: its code
        sec
        sbc #2
        cmp psel
        bne .w
        tax
        lda pitem,x
        cmp #IT_LOG
        bne .w
        lda pamt
        beq .w
        FAR LogLine, SL_LOG
        jmp .b
.w      FAR GmPLine, SL_WORDS
.b
        lda #1
        sta pbuilt
        rts

; PLow: X = the lowest dirty line.
        SUBROUTINE
PLow    ldx #0
        lda plines
        bne .b
        ldx #8
        lda plines+1
.b      lsr
        bcs .x
        inx
        bne .b
.x      rts

; PDraw: half of it, from buf.
        SUBROUTINE
PDraw   jsr PLow
        cpx #8
        bcs .kit
        txa                     ; lines 0-7: picture row 8k
        asl
        asl
        asl
        bcc .st
.kit    lda #ST_ROW
        cpx #9
        bne .st
        lda #KN_ROW
.st     sta trow
        lda phalf
        beq .h
        lda #12
.h      sta tcol
        clc
        adc #buf
        sta tptr
        lda #0
        sta tptr+1
        lda #12
        sta tlen
        txa
        pha
        jsr DrawStr
        pla
        tax
        lda phalf
        bne .done
        inc phalf
        rts
.done   lda #0
        sta phalf
        sta pbuilt
        cpx #8                  ; the line is done
        bcs .hi
        lda PBit,x
        eor #$FF
        and plines
        sta plines
        rts
.hi     txa
        and #7
        tay
        lda PBit,y
        eor #$FF
        and plines+1
        sta plines+1
        rts

        include "map_port.inc"
