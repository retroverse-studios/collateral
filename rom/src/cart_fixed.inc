; This cartridge's routines in the fixed slice: what must run while a RAM
; bank, or another slice, is in the window.
;
;   ChartKern  the chart room's kernel: into RAM bank A, or a blank map
;   CkCopy     bytes from a ROM slice, or zero page, to a RAM bank
;   CkPatch    one sector row's 8 store opcodes into its blocks
;   TitleKern  the title's picture, with a colour for every row
;   RamLoad    bytes from a RAM bank to zero page
;   FarCall    a routine in another slice

; The room's kernel. Entered early in the blank line before the picture.
; Until the RAM holds the kernel, 127 black lines, then the kit's text.
        SUBROUTINE
ChartKern
        lda ckstep
        cmp #CK_DONE
        bcs .go
        sta WSYNC               ; the end of the blank line
        ldx #127
.l      sta WSYNC
        dex
        bne .l
        jmp HiTail              ; early in line 128
.go     lda #BANK_A
        sta $3E
        jmp (ckvec)             ; CkColE or CkColO, in the RAM

; CkCopy: ckcn bytes (1-255) from slice ckcs at ckcsrc to RAM bank ckcb at
; ckcdst (the write half). The source may be zero page (ckcsrc+1 = 0),
; which any slice can read. The bytes must not cross a page of the write
; half. 64 bytes take about 2,200 cycles.
        SUBROUTINE
CkCopy  ldy #0
.l      lda ckcs
        sta $3F
        lda (ckcsrc),y
        tax
        lda ckcb
        sta $3E
        txa
        sta (ckcdst),y
        iny
        cpy ckcn
        bne .l
        lda curslice
        sta $3F
        rts

; CkPatch: X = sector row 0-7. Writes ckop[0..7] as the opcodes of that
; row's even and odd blocks, in bank A for rows 0-3 and B for 4-7.
; About 350 cycles.
        SUBROUTINE
CkPatch lda #BANK_A
        cpx #4
        bcc .a
        lda #BANK_B
.a      sta $3E
        txa
        and #3
        tax
        lda PatE,x
        sta ckcdst
        lda PatO,x
        sta ckcsrc
        lda #>(CkBE0 + $400)
        sta ckcdst+1
        sta ckcsrc+1
        ldy #0
        ldx #0
.l      lda ckop,x
        sta (ckcdst),y
        sta (ckcsrc),y
        iny
        iny
        iny
        inx
        cpx #8
        bne .l
        lda curslice
        sta $3F
        rts

PatE    .byte <CkBE0, <CkBE1, <CkBE2, <CkBE3
PatO    .byte <CkBO0, <CkBO1, <CkBO2, <CkBO3

; ---------------------------------------------------------------- the title
; The title's kernel: the kit's 96 by 80 picture, every row, with one more
; thing: the row's colour. ZoneOf says which zone a row is in, and zc, in
; the title's zero page, the zone's colour (Many Worlds' way). The title
; has no cursor, and the colour takes the cycles the kit spends on it.
; Scanlines or flicker, as the kit's variable flicker says.

        include "title_zone.inc"
        IF >ZoneOf != >(ZoneOf + 79)
            ECHO "ZoneOf crosses a page: its reads would take a cycle more"
            ERR
        ENDIF

; TLINE: the kit's HLINE, with the colour where its cursor was. {7} is 1
; on odd flicker frames, when the players sit 8 dots further right.
        MAC TLINE
        lda {1},y               ; 4
        sta GRP0                ; 7
        lda {2},y               ; 11
        sta GRP1                ; 14
        ldx ZoneOf,y            ; 18
        lda zc,x                ; 22
        sta COLUP0              ; 25
        sta.w COLUP1            ; 29: both before the picture's first dot
        ldx {5},y               ; 33
        IF {7}
        bit frame               ; 36
        ENDIF
        lda {3},y               ; 37 / 40
        sta GRP0                ; 40 / 43
        lda {4},y               ; 44 / 47
        sta GRP1                ; 47 / 50
        stx GRP0                ; 50 / 53
        lda {6},y               ; 54 / 57
        sta GRP1                ; 57 / 60
        ENDM

; Entered from the kit early in the blank line before the picture. 160
; lines, then to the kit's HiEnd (flicker) or HiOff (scanlines), as the
; kit's own kernels end.
        SUBROUTINE
TitleKern
        lda #RAM_PIC
        sta $3E
        ldy #79
        lda flicker
        bne TiFlick
; Scanlines: the kit's loop (KIT.md, "Scanlines, not flicker"). The top
; line sets the row's colour; the bottom line keeps it.
        IF (<*) > $90           ; the loop must not cross a page
        jmp .s
        ALIGN 256
        ENDIF
.s      sta WSYNC
TiS     TLINE COL0,COL2,COL4,COL6,COL8,COL10,0      ; 57
        lda #$80                ; 59: right 8 at the next line's start
        sta HMP0                ; 62
        sta HMP1                ; 65
        lda #0                  ; 67
        sta HMBL                ; 70: the ball stays
        sta WSYNC
        sta HMOVE               ; 3
        lda COL1,y              ; 7
        sta GRP0                ; 10
        lda COL3,y              ; 14
        sta GRP1                ; 17
        ldx COL9,y              ; 21
        nop
        nop
        nop
        nop
        nop                     ; 31
        lda #$80                ; 33: the late HMOVE moves the ball 8 left of this,
        sta HMBL                ; 36: so not at all
        lda COL5,y              ; 40
        sta GRP0                ; 43
        lda COL7,y              ; 47
        sta GRP1                ; 50
        stx GRP0                ; 53
        lda COL11,y             ; 57
        sta GRP1                ; 60
        lda #0                  ; 62
        sta HMP0                ; 65
        sta HMP1                ; 68
        dey                     ; 70
        sta HMOVE               ; 73: late, so 0 is 8 dots left
        bpl TiS                 ; 76, the next line's 0
        IF >TiS != >*
            ECHO "the title's scanline loop crosses a page"
            ERR
        ENDIF
        jmp HiOff
TiFlick lda frame
        lsr
        bcs .odd
.a      sta WSYNC
        TLINE COL0,COL2,COL4,COL6,COL8,COL10,0
        sta WSYNC
        TLINE COL0,COL2,COL4,COL6,COL8,COL10,0
        dey
        bpl .a
        jmp HiEnd
.odd    sta WSYNC
        TLINE COL1,COL3,COL5,COL7,COL9,COL11,1
        sta WSYNC
        TLINE COL1,COL3,COL5,COL7,COL9,COL11,1
        dey
        bpl .odd
        jmp HiEnd

; RamLoad: ckcn bytes (1-255) from RAM bank ckcb at ckcsrc (the read half,
; $F000-$F3FF) to ckcdst, which must not be in the window: zero page.
; The bank stays in the window for the whole copy. About 16 cycles a byte.
        SUBROUTINE
RamLoad lda ckcb
        sta $3E
        ldy #0
.l      lda (ckcsrc),y
        sta (ckcdst),y
        iny
        cpy ckcn
        bne .l
        lda curslice
        sta $3F
        rts

; Snd: Y = a sound effect to start, or $FF to play a frame of it (sound.inc).
; Keeps Y; not from a routine already far.
Snd     lda #<Sound
        sta fvec
        lda #>Sound
        sta fvec+1
        lda #SL_SOUND
        jmp FarCall

; FarCall: A = a slice, fvec = a routine in it. Runs the routine with that
; slice as curslice, so the kit's routines put it back after touching RAM,
; then puts the caller's slice back. Not from a routine already far: one
; fsave. The FAR macro (chart.inc) sets it up.
        SUBROUTINE
FarCall ldx curslice
        stx fsave
        sta curslice
        sta $3F
        jsr .j
        lda fsave
        sta curslice
        sta $3F
        rts
.j      jmp (fvec)
