; The chart's symbols, drawn into the kernel's RAM banks a pair of sectors
; at a time (ChPair), with the icons and what each sector holds. Moved out of
; the chart's slice for room; the chart reaches ChPair by FarCall.

SyBit   .byte 1, 2, 4, 8, 16, 32, 64, 128

; ------------------------------------------------------------------ drawing
; ChPair: the lowest dirty pair. Builds its 7 lines into buf (3 columns of
; 7, bottom line first) and copies each column into the bank.
        SUBROUTINE
ChPair  ldx #0
.f      lda pdirty,x
        bne .byte
        inx
        bne .f
.byte   ldy #0
.b      lsr
        bcs .bit
        iny
        bne .b
.bit    lda pdirty,x            ; clear it
        eor SyBit,y
        sta pdirty,x
        txa
        asl
        asl
        asl
        sta t0
        tya
        ora t0                  ; q = y * 4 + p
        tay
        and #3
        sta cpair
        tya
        lsr
        lsr
        sta crow
        ; the two sectors' icons
        asl
        asl
        asl
        sta t0                  ; the row's first sector
        lda cpair
        asl
        ora t0                  ; the even sector
        pha
        jsr ChIcon
        sta ic0
        pla
        ora #1
        jsr ChIcon
        clc
        adc #14                 ; the odd sector's form
        sta ic1
        ; the bytes: column 0 the even's a, 1 the even's b and the odd's
        ; a, 2 the odd's b
        ldx #0
.l      ldy ic0
        lda Icons,y
        sta buf,x
        lda Icons+1,y
        ldy ic1
        ora Icons,y
        sta buf+7,x
        lda Icons+1,y
        sta buf+14,x
        inc ic0
        inc ic0
        inc ic1
        inc ic1
        inx
        cpx #7
        bne .l
        ; the cursor's corners over its sector, while they show
        lda frame               ; the corners show while frame's bit 4 is set
        and #16
        beq .copy
        lda cursor
        lsr
        lsr
        lsr
        cmp crow
        bne .copy
        lda cursor
        and #7
        lsr
        cmp cpair
        bne .copy
        lda cursor
        and #1
        tax                     ; 0 even, 1 odd
        lda IconOf+ICON_CURSOR
        clc
        adc OddOf,x
        tay
        lda BufOf,x
        tax
        lda #7
        sta t0
.cl     lda Icons,y
        ora buf,x
        sta buf,x
        lda Icons+1,y
        ora buf+7,x
        sta buf+7,x
        iny
        iny
        inx
        dec t0
        bne .cl
.copy   ; three columns of 7 into the bank: rows 0-3 in A, 4-7 in B
        lda #BANK_A
        ldx crow
        cpx #4
        bcc .a
        lda #BANK_B
.a      sta ckcb
        lda #SL_SYMS            ; (the source is buf, in zero page)
        sta ckcs
        lda #7
        sta ckcn
        lda #0
        sta ckcsrc+1
        lda crow
        and #3
        tax
        lda RowAt,x
        sta t0                  ; the index of the sector's bottom line
        lda cpair               ; the first column: 3 * p
        asl
        clc
        adc cpair
        tax
        lda #buf
        sta ckcsrc
        jsr .col
        inx
        lda #buf+7
        sta ckcsrc
        jsr .col
        inx
        lda #buf+14
        sta ckcsrc
.col    lda SymLo,x
        clc
        adc t0
        sta ckcdst
        lda SymHi,x
        adc #4                  ; the bank's write half
        sta ckcdst+1
        txa
        pha
        jsr CkCopy
        pla
        tax
        rts

OddOf   .byte 0, 14
BufOf   .byte 0, 7
RowAt   .byte 21, 14, 7, 0      ; a bank's sector row: its bottom line's index
SymLo   .byte <SYM0, <SYM1, <SYM2, <SYM3, <SYM4, <SYM5
        .byte <SYM6, <SYM7, <SYM8, <SYM9, <SYM10, <SYM11
SymHi   .byte >SYM0, >SYM1, >SYM2, >SYM3, >SYM4, >SYM5
        .byte >SYM6, >SYM7, >SYM8, >SYM9, >SYM10, >SYM11

; ChIcon: A = a sector. Returns the offset in Icons of its even form:
; the ship; else the patrol where last reported; else a port or a lamp;
; else the Wake where last reported.
        SUBROUTINE
ChIcon  tax
        ldy #ICON_SHIP
        cpx ship
        beq .y
        ldy #ICON_PATROL
        cpx rpat
        beq .y
        ldy #ICON_RIVAL         ; Sable, where last reported (M6)
        cpx rsable
        beq .y
        ldy #ICON_WAKE
        lda SySecKind,x
        bne .k
        cpx rwake
        beq .y
        ldy #ICON_BLANK         ; 0: no branch on it
        jmp .y
.k      ldy #ICON_PORT
        asl
        bcs .y                  ; a port
        and #6                  ; a lamp: its number * 2
        lsr
        tax
        lda SyBit,x
        ldy #ICON_DARK
        and lamps
        beq .y
        ldy #ICON_LAMP
.y      lda IconOf,y
        rts


        include "map_syms.inc"
