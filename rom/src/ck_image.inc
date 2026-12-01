; The chart's kernel, assembled for $F000 and run from a RAM bank.
;
; The room copies $F000-$F3FF of this slice into RAM banks A and B, and
; then draws the symbols into them: rows 1-4 of the map in A, 5-8 in B. The kernel runs from
; bank A, and on the grid line under sector row 4 it switches to bank B:
; the next instruction comes from bank B at the same address, where the
; code is the same.
;
; A sector row is 16 TV lines: colour, symbol, colour, ... colour (8 colour
; lines, 7 symbol lines), then a black grid line.
;
; A colour line paints the 8 sectors by storing the background colour 8
; times, 4 cycles apart, which is 12 colour clocks, one sector. Each store
; is sta, stx or sty, so it writes the colour in A, X or Y: the overlay's
; three levels. The room writes each store's opcode to choose the level.
; No players on a colour line. A black playfield over both margins hides
; the background outside the map (CTRLPF reflected: PF0 and PF1 at $F0
; cover clocks 0-31 and 128-159).
;
; A symbol line is the kit's 96-dot picture on black, one 8-dot column in
; two each frame, as the kit draws it, with the kit's timing.
;
; Entered from ChartKern in the fixed slice, early in the blank line before
; the picture, through ckvec. The room has set ckptr, ckcnt, ckrow,
; cksidx, the colours, the playfield and the players' colour in its work.
; Exits to the kit's HiTail early in the 128th line.

        MAC CKBLOCK             ; {1}: where to go after the 8 stores
        sta.w COLUBK
        sta.w COLUBK
        sta.w COLUBK
        sta.w COLUBK
        sta.w COLUBK
        sta.w COLUBK
        sta.w COLUBK
        sta.w COLUBK
        jmp {1}
        ENDM

; The blocks: one for each sector row in a bank, for each frame. All in
; page $F0, so ckptr's high byte never changes.
CkBE0   CKBLOCK CkRetE
CkBE1   CKBLOCK CkRetE
CkBE2   CKBLOCK CkRetE
CkBE3   CKBLOCK CkRetE
CkBO0   CKBLOCK CkRetO
CkBO1   CKBLOCK CkRetO
CkBO2   CKBLOCK CkRetO
CkBO3   CKBLOCK CkRetO
        IF >CkBE0 != >(CkBO3 + 26)
            ECHO "the blocks cross a page"
            ERR
        ENDIF

CkLoE   .byte <CkBE0, <CkBE1, <CkBE2, <CkBE3, <CkBE0, <CkBE1, <CkBE2, <CkBE3
CkLoO   .byte <CkBO0, <CkBO1, <CkBO2, <CkBO3, <CkBO0, <CkBO1, <CkBO2, <CkBO3

; ---------------------------------------------------------------- even frames
; Cycle counts are from the end of the WSYNC.
CkColE  sta WSYNC
        lda #0                  ; 2
        sta GRP0                ; 5
        sta GRP1                ; 8
        lda ckc0                ; 11
        ldx ckc1                ; 14
        ldy ckc2                ; 17
        dec ckcnt               ; 22: the flags survive the stores and jumps
        nop                     ; 24
        jmp (ckptr)             ; 29: stores end at 33, 37 ... 61; jmp back 64
CkRetE  bne CkSymE              ; 67: more colour lines to come
CkGridE sta WSYNC
        lda #0                  ; 2
        sta COLUBK              ; 5
        ldx ckrow               ; 8
        cpx #8                  ; 10
        beq CkExit              ; 12
        lda CkLoE,x             ; 16
        sta ckptr               ; 19
        lda #8                  ; 21
        sta ckcnt               ; 24
        inc ckrow               ; 29
        cpx #4                  ; 31
        bne CkColE              ; 34
        lda #BANK_B             ; 35
        sta $3E                 ; 38: from here, bank B
        lda #27                 ; 40
        sta cksidx              ; 43
        jmp CkColE              ; 46
CkSymE  sta WSYNC
        lda #0                  ; 2
        sta COLUBK              ; 5
        ldy cksidx              ; 8
        lda SYM0,y              ; 12
        sta GRP0                ; 15
        lda SYM2,y              ; 19
        sta GRP1                ; 22
        ldx SYM8,y              ; 26
        nop                     ; 28
        nop                     ; 30
        bit ckcnt               ; 33
        lda SYM4,y              ; 37
        sta GRP0                ; 40
        lda SYM6,y              ; 44
        sta GRP1                ; 47
        stx GRP0                ; 50
        lda SYM10,y             ; 54
        sta GRP1                ; 57
        dec cksidx              ; 62
        jmp CkColE              ; 65

; The 128th line: put back what the kit expects, then its two text lines.
; Entered at cycle 13 from either grid line.
CkExit  sta PF0                 ; 16: A is 0
        sta PF1                 ; 19
        lda #$10                ; 21
        sta CTRLPF              ; 24
        lda #CURSOR_COL         ; 26
        sta COLUPF              ; 29
        lda #CELL_COL           ; 31
        sta COLUP0              ; 34
        sta COLUP1              ; 37
        jmp HiTail              ; 40

; ---------------------------------------------------------------- odd frames
; The players sit 8 dots further right: the middle writes land 3 cycles later.
CkColO  sta WSYNC
        lda #0
        sta GRP0
        sta GRP1
        lda ckc0
        ldx ckc1
        ldy ckc2
        dec ckcnt
        nop
        jmp (ckptr)
CkRetO  bne CkSymO
CkGridO sta WSYNC
        lda #0
        sta COLUBK
        ldx ckrow
        cpx #8
        beq CkExit
        lda CkLoO,x
        sta ckptr
        lda #8
        sta ckcnt
        inc ckrow
        cpx #4
        bne CkColO
        lda #BANK_B
        sta $3E
        lda #27
        sta cksidx
        jmp CkColO
CkSymO  sta WSYNC
        lda #0                  ; 2
        sta COLUBK              ; 5
        ldy cksidx              ; 8
        lda SYM1,y              ; 12
        sta GRP0                ; 15
        lda SYM3,y              ; 19
        sta GRP1                ; 22
        ldx SYM9,y              ; 26
        nop
        nop
        nop
        nop
        nop                     ; 36
        lda SYM5,y              ; 40
        sta GRP0                ; 43
        lda SYM7,y              ; 47
        sta GRP1                ; 50
        stx GRP0                ; 53
        lda SYM11,y             ; 57
        sta GRP1                ; 60
        dec cksidx              ; 65
        jmp CkColO              ; 68


        IF * > $F200
            ECHO "the kernel runs into the symbols"
            ERR
        ENDIF
        ECHO "chart kernel:", [* - $F000]d, "bytes of 512"
        ds $F200 - *, 0
; The symbols: twelve 8-dot columns of 28 lines, bank A's sector rows 1-4
; and bank B's 5-8 at the same place. Blank here: the room draws them
; (chart.inc, ChPair). Nine fit in a page and the other three start the
; next, so no column crosses a page.
SYM0    ds 28, 0
SYM1    ds 28, 0
SYM2    ds 28, 0
SYM3    ds 28, 0
SYM4    ds 28, 0
SYM5    ds 28, 0
SYM6    ds 28, 0
SYM7    ds 28, 0
SYM8    ds 28, 0
        ds 4, 0                 ; to the next page
SYM9    ds 28, 0
SYM10   ds 28, 0
SYM11   ds 28, 0
        IF * > $F400
            ECHO "the image is over 1K"
            ERR
        ENDIF
