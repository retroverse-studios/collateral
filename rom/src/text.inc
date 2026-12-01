; The game's words: the chart's two lines, built into buf for the chart
; room to draw. Reached by FarCall, in the game's slice.

; GmLine1: what line 1 says: a message, or the cursor's sector and its name.
        SUBROUTINE
GmLine1 ldx msg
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
        lda #0                  ; the hold: M3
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
        SUBROUTINE
PutNum  sta pSL
        lda #0
        sta pSH
; PutNum16: pSL, pSH (0-9999) the same way. Uses t0's neighbour mb.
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
        cpy #0
        beq .w                  ; the last digit always shows
        lda mb
        beq .nx
        lda #"0"
.w      sta buf,x
        inx
        lda #1
        sta mb
.nx     dey
        bpl .d
        rts

TenLo   .byte <1, <10, <100, <1000
TenHi   .byte >1, >10, >100, >1000

