; The ship's log: a code to come back to a game later (decisions N;
; model/log.py has the layout and the check, and is the reference).
;
;   LogLine   the port: the code, "> ABCDE FGHJK LMNPQ RSTU", into buf
;   LogStart  the chart, before a new game is dealt: if the title has a code
;             typed, read it. Good: the seed and the level from it, and the
;             rest kept in RAM bank LOGB. Not: back to the title, which says so.
;   LogApply  the chart, after the deal and before the history: the ship as
;             the code has it, docked at the Counting House
;
; The twelve bytes are packed in the kit's scratch, mw to mw+11. Five bytes
; make eight characters of 5 bits, top bit first; the last of the 96 bits
; is not written, so 19 characters.

LOGB            = 6             ; the RAM bank: what the title typed, and the code read
LOG_MAGIC       = $00           ; LOG_IS once the title has set the code up
LOG_STATE       = $01           ; 0 none, 1 typed: read it, 2 read: apply it, 3 refused
LOG_TEXT        = $02           ; 22 characters as shown, spaces and all
LOG_REC         = $20           ; 12: the code's bytes, once read
LOG_IS          = $A5
LB              = mw            ; the twelve bytes, and three more of scratch
        IF pDH+1 != mw+14
            ECHO "log.inc wants the kit's scratch from mw to pDH+1 in one run"
            ERR
        ENDIF

; ------------------------------------------------------------------ writing
        SUBROUTINE
LogLine lda #L_EV               ; flags, trust, gone into buf+0-2
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #buf
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #LEDGER
        sta ckcb
        lda #3
        sta ckcn
        jsr RamLoad
        lda credit              ; credit / 10 at buf+3, (owed + 9) / 10 at buf+6
        sta buf+3
        lda credit+1
        sta buf+4
        ldx #3
        jsr LgDiv10
        lda owed
        clc
        adc #9
        sta buf+6
        lda owed+1
        adc #0
        sta buf+7
        ldx #6
        jsr LgDiv10
        ldx level               ; 0: level (the model's: EASY, NORMAL, HARD), turn
        lda LgModel,x
        lsr
        ror
        ror
        ora turn
        sta LB
        lda fuel                ; 1: fuel, upg, credit's bit 9
        asl
        asl
        ora upg
        asl
        sta LB+1
        lda buf+4
        lsr
        ora LB+1
        sta LB+1
        lda hull                ; 2: hull, owed's bit 8, credit's bit 8, 0
        asl
        sta LB+2
        lda buf+7
        and #1
        ora LB+2
        asl
        sta LB+2
        lda buf+4
        and #1
        ora LB+2
        asl
        sta LB+2
        lda buf+3               ; 3, 4
        sta LB+3
        lda buf+6
        sta LB+4
        lda goods               ; 5: grain, lamps' bits 3-1
        asl
        asl
        asl
        sta LB+5
        lda lamps
        lsr
        ora LB+5
        sta LB+5
        lda goods+1             ; 6: ore, lamps' bit 0, gone's bits 3-2
        asl
        sta LB+6
        lda lamps
        and #1
        ora LB+6
        asl
        asl
        sta LB+6
        lda buf+2
        lsr
        lsr
        ora LB+6
        sta LB+6
        lda buf+1               ; 7: trust, 8: flags, 9: the seed
        sta LB+7
        lda buf
        sta LB+8
        lda rng
        sta LB+9
        lda goods+2             ; 11: parts, gone's bits 1-0, 0
        asl
        asl
        sta LB+11
        lda buf+2
        and #3
        ora LB+11
        asl
        sta LB+11
        jsr LgCheck             ; 10: the check
        sta LB+10
        lda #">"                ; then the characters
        sta buf
        ldx #23
        lda #" "
.sp     sta buf,x
        dex
        bne .sp
        lda #0
        sta tcol                ; characters written
        ldx #0
        jsr LgGroup
        ldx #5
        jsr LgGroup
        ldx #10
        ; fall through: the last three

; LgGroup: bytes LB+X to LB+X+4 as eight characters (after 19, none).
LgGroup lda LB,x                ; s0 = b0 >> 3
        lsr
        lsr
        lsr
        jsr LgEmit
        lda LB,x                ; s1 = (b0 & 7) << 2 | b1 >> 6
        and #7
        asl
        asl
        sta trow
        lda LB+1,x
        asl
        rol
        rol
        and #3
        ora trow
        jsr LgEmit
        lda LB+1,x              ; s2 = (b1 >> 1) & 31
        lsr
        and #31
        jsr LgEmit
        lda LB+1,x              ; s3 = (b1 & 1) << 4 | b2 >> 4
        and #1
        asl
        asl
        asl
        asl
        sta trow
        lda LB+2,x
        lsr
        lsr
        lsr
        lsr
        ora trow
        jsr LgEmit
        lda LB+2,x              ; s4 = (b2 & 15) << 1 | b3 >> 7
        and #15
        asl
        sta trow
        lda LB+3,x
        asl
        lda #0
        rol
        ora trow
        jsr LgEmit
        lda LB+3,x              ; s5 = (b3 >> 2) & 31
        lsr
        lsr
        and #31
        jsr LgEmit
        lda LB+3,x              ; s6 = (b3 & 3) << 3 | b4 >> 5
        and #3
        asl
        asl
        asl
        sta trow
        lda LB+4,x
        lsr
        lsr
        lsr
        lsr
        lsr
        ora trow
        jsr LgEmit
        lda LB+4,x              ; s7 = b4 & 31
        and #31
        ; fall through

; LgEmit: A = a character's 5 bits: into buf at its place. Keeps X.
LgEmit  ldy tcol
        cpy #LENGTH
        bcs .x
        stx tlen
        tax
        lda LgAlpha,x
        ldx LgPos,y
        sta buf,x
        inc tcol
        ldx tlen
.x      rts

LENGTH  = 19
LgModel .byte 1, 2, 0           ; the ROM's NORMAL, HARD, EASY as the model numbers them
LgRom   .byte 2, 0, 1           ; and back
LgAlpha .byte "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"
LgPos   .byte 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18, 20, 21, 22, 23

; LgCheck: bytes 0-9 and 11 put through c = rotate_left(c) ^ byte: in A.
        SUBROUTINE
LgCheck lda #0
        ldx #0
.c      cmp #$80                ; rotate left: the top bit round to the bottom
        rol
        eor LB,x
        inx
        cpx #10
        bne .n
        inx                     ; past the check itself
.n      cpx #12
        bne .c
        rts

; LgDiv10: buf+X, buf+X+1 (16 bits) divided by 10, the remainder in buf+X+2.
        SUBROUTINE
LgDiv10 lda #0
        sta buf+2,x
        ldy #16
.l      asl buf,x
        rol buf+1,x
        rol buf+2,x
        lda buf+2,x
        sec
        sbc #10
        bcc .s
        sta buf+2,x
        inc buf,x
.s      dey
        bne .l
        rts

; ------------------------------------------------------------------ reading
; LogStart: Y = 1 if it did anything (the unit is spent), else 0.
        SUBROUTINE
LogStart
        lda #LOG_STATE
        ldx #1
        jsr LgLoad
        lda buf
        cmp #1
        beq .read
        ldy #0
        rts
.read   lda #LOG_TEXT           ; the characters, spaces dropped: 5 bits each
        ldx #22
        jsr LgLoad
        ldx #0
        ldy #0
.c      lda buf,x
        cmp #" "
        beq .nc
        sec
        sbc #32
        bcc .bj
        cmp #64
        bcs .bj
        sty t0
        tay
        lda LgVal,y
        ldy t0
        cmp #32
        bcs .bj
        sta buf,y
        iny
.nc     inx
        cpx #22
        bne .c
        cpy #LENGTH
        beq .n19
.bj     jmp .bad
.n19
        lda #0                  ; the last group's missing characters
        sta buf+19
        sta buf+20
        sta buf+21
        sta buf+22
        sta buf+23
        ldx #0
        ldy #0
        jsr LgBytes
        ldx #5
        ldy #8
        jsr LgBytes
        ldx #10
        ldy #16
        jsr LgBytes
        jsr LgCheck
        cmp LB+10
        bne .bad
        lda LB+2                ; the bit that is always 0
        lsr
        bcs .bad
        lda LB                  ; the level, 0-2
        cmp #3*64
        bcs .bad
        and #63                 ; the turn, 1 to the last
        beq .bad
        cmp #LOAN_TURNS+1
        bcs .bad
        lda LB+2                ; the hull, to the top
        cmp #(HULL_MAX+1)*8
        bcs .bad
        jsr LgCredit            ; credit in tens, to 999: A high, buf+2 low
        cmp #>1000
        bcc .cok
        bne .bad
        lda buf+2
        cmp #<1000
        bcs .bad
.cok    lda LB+2                ; owed: not 0
        and #4
        ora LB+4
        beq .bad
        lda LB                  ; good: the level and the seed
        rol
        rol
        rol
        and #3
        tax
        lda LgRom,x
        sta level
        lda LB+9
        sta seed
        sta seed+1
        lda #LB                 ; the bytes, for LogApply
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+LOG_REC)
        sta ckcdst
        lda #>($F400+LOG_REC)
        sta ckcdst+1
        lda #12
        sta ckcn
        lda #LOGB
        sta ckcb
        jsr CkCopy
        lda #2
        bne .state
.bad    lda #0                  ; refused: back to the title, which says so
        sta nextroom
        sta over
        lda #3
.state  sta buf
        lda #buf
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+LOG_STATE)
        sta ckcdst
        lda #>($F400+LOG_STATE)
        sta ckcdst+1
        lda #1
        sta ckcn
        lda #LOGB
        sta ckcb
        jsr CkCopy
        ldy #1
        rts

; LgCredit: credit in tens, from the bytes: its high bits in A, low in
; buf+2. (t0 is one of the bytes: trow is the scratch here.)
        SUBROUTINE
LgCredit
        lda LB+1                ; bit 9
        and #1
        asl
        sta trow
        lda LB+2                ; bit 8
        lsr
        and #1
        ora trow
        sta trow
        lda LB+3
        sta buf+2
        lda trow
        rts

; LgBytes: characters buf+Y to buf+Y+7 into bytes LB+X to LB+X+4.
        SUBROUTINE
LgBytes lda buf,y               ; b0 = s0 << 3 | s1 >> 2
        asl
        asl
        asl
        sta LB,x
        lda buf+1,y
        lsr
        lsr
        ora LB,x
        sta LB,x
        lda buf+1,y             ; b1 = (s1 & 3) << 6 | s2 << 1 | s3 >> 4
        ror
        ror
        ror
        and #$C0
        sta LB+1,x
        lda buf+2,y
        asl
        ora LB+1,x
        sta LB+1,x
        lda buf+3,y
        lsr
        lsr
        lsr
        lsr
        ora LB+1,x
        sta LB+1,x
        lda buf+3,y             ; b2 = (s3 & 15) << 4 | s4 >> 1
        asl
        asl
        asl
        asl
        sta LB+2,x
        lda buf+4,y
        lsr
        ora LB+2,x
        sta LB+2,x
        lda buf+4,y             ; b3 = (s4 & 1) << 7 | s5 << 2 | s6 >> 3
        ror
        ror
        and #$80
        sta LB+3,x
        lda buf+5,y
        asl
        asl
        ora LB+3,x
        sta LB+3,x
        lda buf+6,y
        lsr
        lsr
        lsr
        ora LB+3,x
        sta LB+3,x
        lda buf+6,y             ; b4 = (s6 & 7) << 5 | s7
        asl
        asl
        asl
        asl
        asl
        ora buf+7,y
        sta LB+4,x
        rts

; LgLoad: A = an offset in bank LOGB, X = how many bytes: into buf.
        SUBROUTINE
LgLoad  sta ckcsrc
        stx ckcn
        lda #>$F000
        sta ckcsrc+1
        lda #buf
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #LOGB
        sta ckcb
        jmp RamLoad

; ------------------------------------------------------------------ applying
        SUBROUTINE
LogApply
        lda #LOG_STATE
        ldx #1
        jsr LgLoad
        lda buf
        cmp #2
        beq .go
        ldy #0                  ; nothing to do: Y = 0
        rts
.go     lda #LOG_REC
        ldx #12
        jsr LgLoad
        ldx #11
.c      lda buf,x
        sta LB,x
        dex
        bpl .c
        lda LB                  ; the turn
        and #63
        sta turn
        sta dturn
        lda LB+1                ; fuel, upg
        lsr
        lsr
        lsr
        sta fuel
        lda LB+1
        lsr
        and #3
        sta upg
        lda LB+2
        lsr
        lsr
        lsr
        sta hull
        jsr LgCredit            ; credit = tens * 10
        sta credit+1
        lda buf+2
        sta credit
        ldx #credit
        jsr LgTimes10
        lda LB+2                ; owed's bit 8
        lsr
        lsr
        and #1
        sta owed+1
        lda LB+4
        sta owed
        ldx #owed
        jsr LgTimes10
        lda LB+5
        lsr
        lsr
        lsr
        sta goods
        lda LB+6
        lsr
        lsr
        lsr
        sta goods+1
        lda LB+11
        lsr
        lsr
        lsr
        sta goods+2
        lda LB+5                ; lamps: bits 3-1 and 0, and Lantern Row
        and #7
        asl
        sta lamps
        lda LB+6
        lsr
        lsr
        and #1
        ora lamps
        ora #1
        sta lamps
        lda #CH_SEC             ; docked at the Counting House, the cursor on it
        sta ship
        sta cursor
        lda #1
        sta docked
        lda LB+8                ; flags, trust, gone into the ledger
        sta LB+12
        lda LB+7
        sta LB+13
        lda LB+6
        and #3
        asl
        asl
        sta LB+14
        lda LB+11
        lsr
        and #3
        ora LB+14
        sta LB+14
        lda #LB+12
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+L_EV)
        sta ckcdst
        lda #>($F400+L_EV)
        sta ckcdst+1
        lda #3
        sta ckcn
        lda #LEDGER
        sta ckcb
        jsr CkCopy
        lda #0                  ; done
        sta buf
        sta ckcsrc+1
        lda #buf
        sta ckcsrc
        lda #<($F400+LOG_STATE)
        sta ckcdst
        lda #>($F400+LOG_STATE)
        sta ckcdst+1
        lda #1
        sta ckcn
        lda #LOGB
        sta ckcb
        jsr CkCopy
        ldy #1                  ; the unit is spent
        rts

; LgTimes10: the 16 bits at zero page X, times 10.
        SUBROUTINE
LgTimes10
        asl 0,x                 ; * 2
        rol 1,x
        lda 0,x
        sta tlen
        lda 1,x
        sta trow
        asl 0,x                 ; * 8
        rol 1,x
        asl 0,x
        rol 1,x
        lda 0,x
        clc
        adc tlen
        sta 0,x
        lda 1,x
        adc trow
        sta 1,x
        rts

; ------------------------------------------------------------------ the title's side
; Typing a code on the title (title.inc reaches these by FarCall).
; LgTiGo: start typing a code. The first time, the code is all A.
        SUBROUTINE
LgTiGo lda #LOG_MAGIC
        ldx #tbuf
        ldy #1
        jsr LgTiLoad
        lda tbuf
        cmp #LOG_IS
        beq .on
        ldx #11                 ; "AAAAA AAAAA AAAAA AAAA  ", in two halves
.h      lda LgBlank,x
        sta tbuf,x
        dex
        bpl .h
        lda #LOG_TEXT
        jsr LgLgTiStore12
        ldx #11
.h2     lda LgBlank+12,x
        sta tbuf,x
        dex
        bpl .h2
        lda #LOG_TEXT+12
        jsr LgLgTiStore12
        lda #LOG_IS
        sta tbuf
        lda #LOG_MAGIC
        ldx #1
        jsr LgTiStore
.on     lda #$82
        sta tlog
        lda #0
        sta tcur
        lda #%1111
        jmp LgTiDirty

LgBlank .byte "AAAAA AAAAA AAAAA AAAA  "

; LgTiIn: the stick and the buttons while typing a code.
        SUBROUTINE
LgTiIn lda btnNew
        lsr                     ; RESET: back to the entries
        bcc .r
        lda #2
        sta tlog
        lda #%1111
        jmp LgTiDirty
.r      lda joyNew
        and #$C0
        beq .ud
        ldx tcur                ; left or right: the caret
        asl
        bcc .left
        inx
        cpx #LENGTH
        bcc .c
        ldx #0
        beq .c
.left   dex
        bpl .c
        ldx #LENGTH-1
.c      stx tcur
        lda #%0010
        jsr LgTiDirty
.ud     lda joyNew
        and #$30
        beq .f
        and #$10                ; up: the next character, down: the one before
        php
        jsr LgTiCol
        clc
        adc #LOG_TEXT
        sta t0
        ldx #tbuf
        ldy #1
        jsr LgTiLoad
        ldx #31                 ; which of the 32 it is
.w      lda LgAlpha,x
        cmp tbuf
        beq .got
        dex
        bpl .w
        inx
.got    plp
        beq .dn
        inx
        txa
        and #31
        bpl .put
.dn     dex
        txa
        and #31
.put    tax
        lda LgAlpha,x
        sta tbuf
        lda t0
        ldx #1
        jsr LgTiStore
        lda tlog                ; the refusal is forgotten once the code changes
        and #$BF
        sta tlog
        lda #%0101
        jsr LgTiDirty
.f      lda btnNew
        bpl .x
        lda #1                  ; fire: the chart reads it as it deals
        jsr LgTiState
        lda #$FF
        sta over
        lda #ROOM_CHART
        sta nextroom
.x      rts

; LgTiCol: the caret's column in the code as shown: tcur + tcur / 5.
        SUBROUTINE
LgTiCol   lda tcur
        ldx #0
.d      cmp #5
        bcc .x
        sbc #5
        inx
        bne .d
.x      txa
        clc
        adc tcur
        rts

; LgTiLine: line X while typing a code: 0 the code, 1 the caret,
; 2 how, or that the last was refused, 3 the buttons.
        SUBROUTINE
LgTiLine
        lda tcol                ; the line (TiText put it here)
        bne .caret
        lda thalf               ; the code, from the bank
        beq .h
        lda #12
.h      clc
        adc #LOG_TEXT
        ldx #tbuf
        ldy #12
        jsr LgTiLoad
        jmp .buf
.caret  cmp #1
        bne .words
        ldx #11
        lda #" "
.s      sta tbuf,x
        dex
        bpl .s
        jsr LgTiCol               ; the caret, if it is in this half
        sec
        sbc #12
        bcs .right
        adc #12
        ldx thalf
        bne .buf
        beq .put
.right  ldx thalf
        beq .buf
.put    tax
        lda #"^"
        sta tbuf,x
.buf    lda #tbuf
        sta tptr
        lda #0
        sta tptr+1
        jmp LgTiHalf
.words  ldy #0                  ; line 2: how, or the refusal; line 3: the buttons
        cmp #2
        bne .w
        bit tlog
        bvc .w2
        ldy #2
        bne .w2
.w      ldy #1
.w2     lda LgTxLo,y
        sta tptr
        lda LgTxHi,y
        sta tptr+1
        lda thalf
        beq LgTiHalf
        lda tptr
        clc
        adc #12
        sta tptr
        bcc LgTiHalf
        inc tptr+1
        ; fall through

; LgTiHalf: half a line from tptr, at the half thalf of line trow.
LgTiHalf  ldx #0
        lda thalf
        beq .c
        ldx #12
.c      stx tcol
        lda #12
        sta tlen
        jsr DrawStr
        ; fall through

; LgTiDone: a half line drawn. After the right half, the line is done: its
; bit, the lowest, off.
LgTiDone  lda thalf
        eor #1
        sta thalf
        bne .x
        lda tdirty
        sec
        sbc #1
        and tdirty
        sta tdirty
.x      rts

LgTx0   .byte "UP, DOWN: THE LETTERS   "
LgTx1   .byte "FIRE: SAIL   RESET: BACK"
LgTx2   .byte "THAT IS NOT A SHIP'S LOG"
LgTxLo  .byte <LgTx0, <LgTx1, <LgTx2
LgTxHi  .byte >LgTx0, >LgTx1, >LgTx2

; LgTiDirty: A = title lines to draw again (as the title's TiDirty).
        SUBROUTINE
LgTiDirty
        ora tdirty
        sta tdirty
        lda #0
        sta thalf
        rts

; LgTiInit: from TitleInit. A code the chart refused: typing it again.
        SUBROUTINE
LgTiInit
        lda #LOG_MAGIC
        ldx #tbuf
        ldy #2
        jsr LgTiLoad
        lda tbuf
        cmp #LOG_IS
        bne .x
        lda tbuf+1
        cmp #3
        bne .x
        lda #0
        jsr LgTiState
        lda #0
        sta tcur
        lda #$C2
        sta tlog
.x      rts

; LgTiLoad: A = an offset in bank LOGB, X = where in zero page, Y = how many.
; LgTiStore: A = an offset, X = how many, from tbuf. LgLgTiStore12: 12 from tbuf.
; LgTiState: A = the log's state.
        SUBROUTINE
LgTiLoad  sta ckcsrc
        stx ckcdst
        sty ckcn
        lda #>$F000
        sta ckcsrc+1
        lda #0
        sta ckcdst+1
        lda #LOGB
        sta ckcb
        jmp RamLoad
LgTiState sta tbuf
        lda #LOG_STATE
        ldx #1
        bne LgTiStore
LgLgTiStore12
        ldx #12
LgTiStore stx ckcn
        clc
        adc #<$F400
        sta ckcdst
        lda #>$F400
        sta ckcdst+1
        lda #tbuf
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #LOGB
        sta ckcb
        jmp CkCopy


; Each character's 5 bits, by its code less 32; $FF: not one of them.
LgVal
        .byte $FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF,$FF
        .byte $FF,$FF,$18,$19,$1A,$1B,$1C,$1D,$1E,$1F,$FF,$FF,$FF,$FF,$FF,$FF
        .byte $FF,$00,$01,$02,$03,$04,$05,$06,$07,$FF,$08,$09,$0A,$0B,$0C,$FF
        .byte $0D,$0E,$0F,$10,$11,$12,$13,$14,$15,$16,$17,$FF,$FF,$FF,$FF,$FF
