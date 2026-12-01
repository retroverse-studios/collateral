; The chart test room. On entering it copies the kernel into RAM banks A
; and B (32 pieces of 64 bytes), writes each sector row's store opcodes
; for the overlay, draws two lines of text, and then shows the map. Fire
; switches between the two overlays, which rewrites only the opcodes.

CK_PATCH        = 32            ; ckstep 0-31: copying
CK_TEXT         = 40            ; 32-39: a sector row's opcodes each
CK_DONE         = 44            ; 40-43: half lines of text

; The chart's symbols are drawn half a frame each, timed for the players'
; flicker places, so the room flickers whatever the menu says. A scanline
; chart needs its own kernel: docs/decisions.md, 12.
        SUBROUTINE
ChartInit
        lda #1
        sta flicker
        lda #0
        sta ckready
        sta ckstep
        sta ckover
        rts

        SUBROUTINE
ChartWork
        sta ckspell
        tax                     ; set the flags from A
        bne .units
        lda ckready             ; before the picture, once ready: the
        beq .units              ; kernel's set-up first, while time is sure
        jsr CkFrame
        lda btnNew              ; fire: the other overlay
        bpl .units
        lda ckover
        eor #1
        sta ckover
        lda #CK_PATCH
        sta ckstep
.units  lda ckstep
        cmp #CK_DONE
        bcs .out
        cmp #CK_PATCH
        bcs .patch
        TIME_LEFT 38            ; a copy: 35.4 ticks measured
        bcc .out
        jsr CkChunk
        inc ckstep
        jmp .units
.patch  cmp #CK_TEXT
        bcs .text
        TIME_LEFT 11            ; a row's opcodes: 8.7 ticks measured
        bcc .out
        jsr CkRow
        inc ckstep
        jmp .units
.text   TIME_LEFT TEXT_TICKS+2
        bcc .out
        jsr CkText
        inc ckstep
        lda ckstep
        cmp #CK_DONE
        bne .units
        lda #1                  ; ready: if this is before the picture,
        sta ckready             ; set the kernel up now, inside this unit
        lda ckspell
        bne .out
        jsr CkFrame
.out    rts

; What the kernel needs each frame: 115 cycles measured. Run first in the
; spell before the picture, or by the unit that makes the room ready.
        SUBROUTINE
CkFrame lda frame
        lsr
        bcs .odd
        lda #<CkColE
        sta ckvec
        lda #>CkColE
        sta ckvec+1
        lda #<CkBE0             ; $00: a jmp, not a bne
        jmp .com
.odd    lda #<CkColO
        sta ckvec
        lda #>CkColO
        sta ckvec+1
        lda #<CkBO0
.com    sta ckptr
        lda #>CkBE0
        sta ckptr+1
        lda #8
        sta ckcnt
        lda #1
        sta ckrow
        lda #27
        sta cksidx
        ldx ckover
        lda Col0,x
        sta ckc0
        lda Col1,x
        sta ckc1
        lda Col2,x
        sta ckc2
        lda #$F0
        sta PF0
        sta PF1
        lda #0
        sta PF2
        sta COLUPF
        lda #$11
        sta CTRLPF
        lda #$0E
        sta COLUP0
        sta COLUP1
        rts

; The overlays' colours: danger, news age. Rough NTSC guesses.
Col0    .byte $C4, $AC          ; safe green; fresh light blue
Col1    .byte $26, $86          ; caution amber; old blue
Col2    .byte $44, $82          ; danger red; stale dark blue

; One piece of the copy: ckstep 0-15 into bank A, 16-31 into bank B.
; Bank B's first 512 bytes are the code, from the same slice as A's.
        SUBROUTINE
CkChunk lda ckstep
        and #15
        tax
        lsr
        lsr                     ; the page, 0-3
        tay
        clc
        adc #$F0
        sta ckcsrc+1
        tya
        adc #$F4
        sta ckcdst+1
        txa
        and #3
        tax
        lda ChunkLo,x
        sta ckcsrc
        sta ckcdst
        lda #SL_CKA
        sta ckcs
        lda #BANK_A
        sta ckcb
        lda ckstep
        cmp #16
        bcc .go
        lda #BANK_B
        sta ckcb
        cpy #2                  ; pages 2-3 of bank B: its own symbols
        bcc .go
        lda #SL_CKB
        sta ckcs
.go     jmp CkCopy

ChunkLo .byte 0, 64, 128, 192

; One sector row's opcodes: ckstep - CK_PATCH is the row.
        SUBROUTINE
CkRow   lda ckstep
        sec
        sbc #CK_PATCH
        pha
        asl
        asl
        asl                     ; row * 8
        ldx ckover
        beq .d
        clc
        adc #64                 ; the news overlay follows the danger one
.d      tay
        ldx #0
.l      lda OvDanger,y
        sty t0
        tay
        lda OpOf,y
        sta ckop,x
        ldy t0
        iny
        inx
        cpx #8
        bne .l
        pla
        tax
        jmp CkPatch

OpOf    .byte $8D, $8E, $8C     ; sta, stx, sty abs: level 0, 1, 2

        include "ck_over.inc"

; One half line of text: ckstep - CK_TEXT is 0-3.
        SUBROUTINE
CkText  lda ckstep
        sec
        sbc #CK_TEXT
        tax
        lda TxtRow,x
        sta trow
        lda TxtCol,x
        sta tcol
        cpx #2
        bcs .two
        lda ckover
        asl
        sta t0
        txa
        ora t0
        tax
        bpl .go
.two    inx
        inx                     ; 4, 5
.go     lda TxtLo,x
        sta tptr
        lda TxtHi,x
        sta tptr+1
        lda #12
        sta tlen
        jmp DrawStr

TxtRow  .byte ST_ROW, ST_ROW, KN_ROW, KN_ROW
TxtCol  .byte 0, 12, 0, 12
TxtLo   .byte <TxDanger, <(TxDanger+12), <TxNews, <(TxNews+12), <TxWhere, <(TxWhere+12)
TxtHi   .byte >TxDanger, >(TxDanger+12), >TxNews, >(TxNews+12), >TxWhere, >(TxWhere+12)
TxDanger .byte "DANGER      FIRE: NEXT  "
TxNews  .byte "NEWS AGE    FIRE: NEXT  "
TxWhere .byte "C4 HALFWAY  PATROL 3 OLD"
