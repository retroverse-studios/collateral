; The game's words: the chart's two lines and the port's ten, built into
; buf for the room to draw. In their own slice, reached by FarCall.

; GmLine1: what line 1 says: how the game ended, a message, or the
; cursor's sector and its name.
        SUBROUTINE
GmLine1 lda over
        beq .play
        jmp GmEnd
.play   ldx msg
        beq .sec
        lda MsgLo,x
        sta tptr
        lda MsgHi,x
        sta tptr+1
        ldy #23
.m      lda (tptr),y
        sta buf,y
        dey
        bpl .m
        rts
.sec    lda cursor
        and #7
        clc
        adc #"A"
        sta buf
        lda cursor
        lsr
        lsr
        lsr
        clc
        adc #"1"
        sta buf+1
        lda #" "
        sta buf+2
        ldx cursor
        ldy SecName,x
        lda NameLo,y
        sta tptr
        lda NameHi,y
        sta tptr+1
        ldy #0
.n      lda (tptr),y
        sta buf+3,y
        iny
        cpy #NAME_LEN
        bne .n
        lda #" "
.p      sta buf+3,y
        iny
        cpy #21
        bne .p
        rts

; GmLine2: the gauges and the turn, as the model's line2():
; "F12 H16 C0 $300 TURN 1", with T for TURN when that will not fit.
        SUBROUTINE
GmLine2 ldx #0
        lda #"F"
        sta buf,x
        inx
        lda fuel
        jsr PutNum
        lda #" "
        sta buf,x
        inx
        lda #"H"
        sta buf,x
        inx
        lda hull
        jsr PutNum
        lda #" "
        sta buf,x
        inx
        lda #"C"
        sta buf,x
        inx
        jsr GmHeld
        jsr PutNum
        lda #" "
        sta buf,x
        inx
        lda #"$"
        sta buf,x
        inx
        lda credit
        sta pSL
        lda credit+1
        sta pSH
        jsr PutNum16
        ; " TURN " and the turn's digits must fit in what is left
        stx t0
        lda #9
        cmp turn                ; carry set: one digit
        lda #24-8               ; " TURN nn" is 8; " TURN n" is 7
        adc #0
        cmp t0
        bcc .short
        ldy #0
.t      lda TurnW,y
        sta buf,x
        inx
        iny
        cpy #6
        bne .t
        beq .num
.short  lda #" "
        sta buf,x
        inx
        lda #"T"
        sta buf,x
        inx
.num    lda turn
        jsr PutNum
        lda #" "
.pad    cpx #24
        bcs .x
        sta buf,x
        inx
        bne .pad
.x      rts

TurnW   .byte " TURN "

; PutNum: A (0-255) in decimal at buf,x, no leading zeros. X moves on.
; One-byte sums: hundreds, tens, and what is left is the units. Uses t0, mb.
        SUBROUTINE
PutNum  ldy #0
        sty mb                  ; 1 once a digit has been written
        ldy #"0"
.h      cmp #100
        bcc .ph
        sbc #100                ; carry is set
        iny
        bne .h
.ph     sta t0
        cpy #"0"
        beq .t
        sty buf,x
        inx
        inc mb
.t      lda t0
        ldy #"0"
.tl     cmp #10
        bcc .pt
        sbc #10
        iny
        bne .tl
.pt     sta t0
        cpy #"0"
        bne .wt
        lda mb
        beq .u
.wt     sty buf,x
        inx
.u      lda t0
        ora #"0"
        sta buf,x
        inx
        rts

; PutNum16: pSL, pSH (0-9999) the same way: thousands, hundreds, tens by
; subtraction, and what is left is the units. Uses t0, mb, pDL.
        SUBROUTINE
PutNum16
        lda #0
        sta mb                  ; 1 once a digit has been written
        ldy #3
.d      lda #"0"
        sta t0
.s      lda pSL                 ; subtract this power of ten while it goes
        sec
        sbc TenLo,y
        sta pDL
        lda pSH
        sbc TenHi,y
        bcc .put
        sta pSH
        lda pDL
        sta pSL
        inc t0
        bne .s
.put    lda t0
        cmp #"0"
        bne .w
        lda mb
        beq .nx
        lda #"0"
.w      sta buf,x
        inx
        lda #1
        sta mb
.nx     dey
        bne .d
        lda pSL                 ; the units: what is left
        ora #"0"
        sta buf,x
        inx
        rts

TenLo   .byte <1, <10, <100, <1000
TenHi   .byte >1, >10, >100, >1000


; GmHeld: A = units in the hold: goods and the jobs aboard.
        SUBROUTINE
GmHeld  lda goods
        clc
        adc goods+1
        adc goods+2
        adc cargo
        rts

; GmEnd: line 1 once the game is over. "PAID. THE SHIP IS YOURS", or how
; it ended and how far short of the loan the ship was: "SEIZED: 126 SHORT".
        SUBROUTINE
GmEnd   ldx #0
        cmp #END_PAID
        bne .lost
.p      lda PaidW,x
        sta buf,x
        inx
        cpx #24
        bne .p
        rts
.lost   sec
        sbc #1
        asl
        asl
        asl
        tay
.w      lda EndWord,y
        cmp #" "
        beq .short
        sta buf,x
        inx
        iny
        cpx #8
        bne .w
.short  lda #":"
        sta buf,x
        inx
        lda #" "
        sta buf,x
        inx
        lda owed                ; owed less credit, or 0
        sec
        sbc credit
        sta pSL
        lda owed+1
        sbc credit+1
        sta pSH
        bcs .n
        lda #0
        sta pSL
        sta pSH
.n      jsr PutNum16
        ldy #0
.s      lda ShortW,y
        sta buf,x
        inx
        iny
        cpy #6
        bne .s
        jmp PadOut

PaidW   .byte "PAID. THE SHIP IS YOURS "

; GmSeed: an ending's last line: the game's seed, in hex, and its level, so a
; game can be compared or played again (decisions 19). "SEED 3F2A  NORMAL"
        SUBROUTINE
GmSeed  ldx #0
        jsr Put4
        .byte "SEED"
        lda #" "
        sta buf,x
        inx
        lda seed+1
        jsr .hex
        lda seed
        jsr .hex
        jsr Put2
        .byte "  "
        lda level               ; NORMAL, HARD, EASY: 6 a name
        asl
        adc level
        asl
        tay
        lda #6
        sta t0
.n      lda LevelW,y
        sta buf,x
        inx
        iny
        dec t0
        bne .n
        jmp PadOut
.hex    pha
        lsr
        lsr
        lsr
        lsr
        jsr .d
        pla
        and #15
.d      cmp #10
        bcc .dn
        adc #"A"-"0"-11         ; carry set
.dn     adc #"0"
        sta buf,x
        inx
        rts

LevelW  .byte "NORMALHARD  EASY  "
ShortW  .byte " SHORT"

; PadOut: spaces from buf,x to the end of the line.
        SUBROUTINE
PadOut  lda #" "
.p      cpx #24
        bcs .x
        sta buf,x
        inx
        bne .p
.x      rts

; ------------------------------------------------------------------ the port
; GmPLine: line t0 of the port's screen (port.inc):
;   0  the port's name, and the loan: "HALFWAY        OWED 1250"
;   1  the gauges and the turn: "F12 H16 C4/16 $1300 T12"
;   2+ the items, the chosen one with "> " before it
        SUBROUTINE
GmPLine ldx #0
        lda t0
        bne .l1
        ldy pport               ; the name, then OWED
        lda PNameLo,y
        sta tptr
        lda PNameHi,y
        sta tptr+1
        ldy #0
.nm     lda (tptr),y
        sta buf,x
        inx
        iny
        cpy #14
        bne .nm
        jsr Put4
        .byte " OWE"
        jsr Put2
        .byte "D "
        lda owed
        sta pSL
        lda owed+1
        sta pSH
        jsr PutNum16
        jmp PadOut
.l1     cmp #1
        bne .item
        lda #"F"
        sta buf,x
        inx
        lda fuel
        jsr PutNum
        jsr Put2
        .byte " H"
        lda hull
        jsr PutNum
        jsr Put2
        .byte " C"
        jsr GmHeld
        jsr PutNum
        lda #"/"
        sta buf,x
        inx
        lda upg
        lsr
        lda #HOLD_MAX
        bcc .hm
        lda #HOLD_MAX+HOLD_UP
.hm     jsr PutNum
        jsr Put2
        .byte " $"
        lda credit
        sta pSL
        lda credit+1
        sta pSH
        jsr PutNum16
        jsr Put2
        .byte " T"
        lda turn
        jsr PutNum
        jmp PadOut
.item   sec                     ; item t0 - 2, if there is one
        sbc #2
        sta mw
        tay
        dey                     ; past LEAVE? find LEAVE's place
        bmi .first
.chk    lda pitem,y
        cmp #IT_LEAVE
        bne .cn
        jmp .blank
.cn     dey
        bpl .chk
.first  ldy mw
        lda #" "                ; the arrow on the chosen one
        cpy psel
        bne .ar
        lda #">"
.ar     sta buf
        lda #" "
        sta buf+1
        ldx #2
        lda pitem,y
        cmp #3
        bcs .k
        jmp .good
.k      cmp #IT_FUEL
        bne .k4
        jsr Put4
        .byte "REFU"
        jsr Put2
        .byte "EL"
        jsr .amt
        jsr Put4
        .byte " AT "
        lda #FUEL_PRICE
        jsr PutNum
        jmp PadOut
.k4     cmp #IT_REPAIR
        bne .k5
        jsr Put4
        .byte "REPA"
        jsr Put2
        .byte "IR"
        jsr .amt
        jsr Put4
        .byte " AT "
        lda #REPAIR_PRICE
        jsr PutNum
        jmp PadOut
.k5     cmp #IT_PAY
        bne .k6
        jsr Put4
        .byte "PAY "
        lda credit              ; min(credit, owed)
        cmp owed
        lda credit+1
        sbc owed+1
        bcc .c
        lda owed
        ldy owed+1
        jmp .pn
.c      lda credit
        ldy credit+1
.pn     sta pSL
        sty pSH
        jsr PutNum16
        jmp PadOut
.k6     cmp #IT_UPG
        bne .k7
        jsr Put4
        .byte "BIGG"
        jsr Put4
        .byte "ER  "
        dex                     ; "BIGGER " then HOLD or TANK: TANK only
        lda mw                  ; when chosen with the amount 1
        cmp psel
        bne .hold
        lda pamt
        bne .tank
.hold
        jsr Put4
        .byte "HOLD"
        lda #1
        bne .bought
.tank   jsr Put4
        .byte "TANK"
        lda #2
.bought and upg
        beq .price
        jsr Put4
        .byte ": DO"
        jsr Put2
        .byte "NE"
        jmp PadOut
.price  lda #" "
        sta buf,x
        inx
        lda #HOLD_UP_PRICE
        jsr PutNum
        jmp PadOut
.k7     cmp #IT_JOB
        bne .leave
        lda pjob
        bpl .job
        jsr Put4
        .byte "NO J"
        jsr Put4
        .byte "OB H"
        jsr Put2
        .byte "ER"
        lda #"E"
        sta buf,x
        inx
        jmp PadOut
.job    lda pjob+1              ; "4 TO PLENTY $180": the name cut to 9
        jsr PutNum
        jsr Put4
        .byte " TO "
        ldy pjob
        lda PNameLo,y
        sta tptr
        lda PNameHi,y
        sta tptr+1
        ldy #0                  ; up to 9 characters, without the spaces after
.jn     lda (tptr),y
        sta buf,x
        inx
        iny
        cpy #9
        bne .jn
.jt     lda buf-1,x
        cmp #" "
        bne .je
        dex
        bne .jt
.je     jsr Put2
        .byte " $"
        lda pjob+2
        sta pSL
        lda pjob+3
        sta pSH
        jsr PutNum16
        jmp PadOut
.leave  cmp #IT_LOG
        bne .lv
        lda cargo               ; "SHIP'S LOG", or why not
        bne .lj
        jsr Put4
        .byte "SHIP"
        jsr Put4
        .byte "'S L"
        jsr Put2
        .byte "OG"
        jmp PadOut
.lj     jsr Put4
        .byte "LOG:"
        jsr Put4
        .byte " JOB"
        jsr Put4
        .byte "S AB"
        jsr Put4
        .byte "OARD"
        jmp PadOut
.lv     jsr Put4
        .byte "LEAV"
        lda #"E"
        sta buf,x
        inx
        jmp PadOut
.blank  ldx #0
        jmp PadOut
.amt    lda mw                  ; " n" for refuel and repair, when chosen
        cmp psel
        bne .na
        lda #" "
        sta buf,x
        inx
        lda pamt
        jmp PutNum
.na     rts
.good   tay                     ; "SELL 3 GRAIN AT 54", "BUY 12 GRAIN AT 54",
        sty mw+1                ; or "GRAIN AT 54"
        lda pamt
        ldy psel
        cpy mw
        beq .g1
        lda #0                  ; an item not chosen shows no amount
.g1     sta r2                  ; (Put uses Y)
        tay
        beq .gname
        bmi .gsell
        jsr Put4
        .byte "BUY "
        lda r2
        jsr PutNum
        jmp .gsp
.gsell  jsr Put4
        .byte "SELL"
        lda #" "
        sta buf,x
        inx
        lda r2
        eor #$FF
        clc
        adc #1
        jsr PutNum
.gsp    lda #" "
        sta buf,x
        inx
.gname  lda mw+1                ; the good's name
        asl
        sta t0
        asl
        adc t0                  ; * 6
        tay
        lda #6
        sta t0
.gn     lda GoodName,y
        cmp #" "
        beq .ge
        sta buf,x
        inx
        iny
        dec t0
        bne .gn
.ge     jsr Put4
        .byte " AT "
        lda pport               ; the price: base + drift + any shortage
        asl
        adc pport
        adc mw+1
        tay
        lda WBase,y
        ldy mw+1
        clc
        adc poffs,y
        sta t0
        lda pshort
        beq .gp
        and #$C0
        asl
        rol
        rol
        cmp mw+1
        bne .gp
        lda pshort
        and #63
        clc
        adc t0
        sta t0
.gp     lda t0
        jsr PutNum
        jmp PadOut

; Put2, Put4: the 2 or 4 characters after the jsr, at buf,x. X moves on;
; Y and tptr are used.
        SUBROUTINE
Put2    lda #2
        bne Put
Put4    lda #4
Put     sta pDH                 ; how many
        pla                     ; the return address: the jsr's last byte
        sta tptr
        pla
        sta tptr+1
        ldy #1
.c      lda (tptr),y
        sta buf,x
        inx
        iny
        dec pDH
        bne .c
        dey                     ; back past the characters
        tya
        clc
        adc tptr
        sta tptr
        bcc .h
        inc tptr+1
.h      lda tptr+1
        pha
        lda tptr
        pha
        rts
