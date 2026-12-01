; This cartridge's routines in the fixed slice: what must run while a RAM
; bank, or another slice, is in the window.
;
;   ChartKern  the chart room's kernel: into RAM bank A, or a blank map
;   CkCopy     64 bytes from a ROM slice to a RAM bank
;   CkPatch    one sector row's 8 store opcodes into its blocks
;   CartMenuInit  the menu's start: the player's picture, then the kit's
;   PicInit    the picture's switch: the other picture, back to the menu

; The room's kernel. Entered early in the blank line before the picture.
; Until the RAM holds the kernel, 127 black lines, then the kit's text.
        SUBROUTINE
ChartKern
        lda ckready
        bne .go
        sta WSYNC               ; the end of the blank line
        ldx #127
.l      sta WSYNC
        dex
        bne .l
        jmp HiTail              ; early in line 128
.go     lda #BANK_A
        sta $3E
        jmp (ckvec)             ; CkColE or CkColO, in the RAM

; CkCopy: 64 bytes from slice ckcs at ckcsrc to RAM bank ckcb at ckcdst
; (the write half). ckcdst is a multiple of 64, so no write crosses a page.
; About 2,200 cycles.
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
        cpy #64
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

; The menu's start. The chart room always flickers, so coming back puts the
; player's choice back. Just after a switch, the menu shows that item.
        SUBROUTINE
CartMenuInit
        jsr MenuInit            ; slice SL_MENU is in the window
        lda picture
        and #1
        sta flicker
        bit picture
        bpl .x
        sta picture             ; bit 7 off
        lda #ITEM_PICTURE
        sta msel
.x      rts

; The picture's switch: started from the menu like a room, it turns the
; picture over and goes straight back.
        SUBROUTINE
PicInit lda picture
        eor #1
        ora #$80
        sta picture
        lda #ROOM_MENU
        sta nextroom
        rts
