; The title, room 0, in place of the kit's menu.
;
; The logo, a rule, the ship among stars, a line of words, two entries and
; a footer. The picture comes from tools/title.py, a column a unit; the
; words are the kit's font. Every row has its zone's colour (the kernel is
; TitleKern, in the fixed slice), and the room changes the colours: a shine
; runs down the logo every two seconds, and the chosen entry is gold.
;
; Up and down choose. Fire on the chart opens it; fire on the picture
; switches between scanlines and flicker, at once.

TI_LINES        = 4             ; the tagline, the two entries, the footer
SEL_COL         = $1E           ; the chosen entry: gold
SHINE_COL       = $0E           ; the shine's middle row
Z_ENTRY         = 17            ; the first entry's zone

        SUBROUTINE
TitleInit
        lda picture             ; the chart forces flicker: put the choice back
        sta flicker
        lda #0
        sta tstep
        sta tsel
        sta thalf
        sta tshine
        lda #%1111
        sta tdirty
        ldx #NZONES-1
.c      lda ZoneCol,x
        sta zc,x
        dex
        bpl .c
        jmp TiLight

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
TitleWork
        tax                     ; set the flags from A
        bne .units
        jsr TiInput
        jsr TiShine
.units  lda tstep
        cmp #12
        bcs .text
        TIME_LEFT 24            ; a column: about 1,300 cycles
        bcc .out
        ldx tstep
        lda TiColLo,x
        sta tsrc
        lda TiColHi,x
        sta tsrc+1
        jsr TiCopy
        inc tstep
        jmp .units
.text   lda tdirty
        beq .out
        TIME_LEFT TEXT_TICKS+2
        bcc .out
        jsr TiText
        jmp .text
.out    rts

        SUBROUTINE
TiInput lda joyNew
        and #$30                ; up or down: the other entry
        beq .nf
        lda tsel
        eor #1
        sta tsel
        lda #%0110
        jsr TiDirty
        jsr TiLight
.nf     lda btnNew
        bpl .x                  ; fire
        lda tsel
        bne .pic
        lda #ROOM_CHART
        sta nextroom
        rts
.pic    lda picture
        eor #1
        sta picture
        sta flicker             ; from the next frame
        lda #%0100
        jmp TiDirty
.x      rts

; TiDirty: A = lines to draw again. Any line half drawn starts again.
        SUBROUTINE
TiDirty ora tdirty
        sta tdirty
        lda #0
        sta thalf
        rts

; TiLight: the chosen entry gold, the other grey.
        SUBROUTINE
TiLight ldx ZoneCol+Z_ENTRY
        ldy #SEL_COL
        lda tsel
        beq .c
        stx zc+Z_ENTRY
        sty zc+Z_ENTRY+1
        rts
.c      sty zc+Z_ENTRY
        stx zc+Z_ENTRY+1
        rts

; TiShine: the logo's colours, with a white row running down it for 22
; frames in every 128, its neighbours at their hue's brightest.
        SUBROUTINE
TiShine inc tshine
        lda tshine
        and #$7F
        lsr
        sta t0                  ; the shine's row, 0-63; under 11 is on the logo
        ldx #10
.c      txa
        sec
        sbc t0                  ; d, this row less the shine's
        beq .mid
        clc
        adc #1                  ; d + 1: 0 or 2 for a neighbour
        and #$FD
        bne .base
        lda ZoneCol,x
        ora #$0E
        bne .s
.mid    lda #SHINE_COL
        bne .s
.base   lda ZoneCol,x
.s      sta zc,x
        dex
        bpl .c
        rts

; TiText: half of the lowest dirty line.
        SUBROUTINE
TiText  ldx #0
        lda tdirty
.f      lsr
        bcs .got
        inx
        bne .f
.got    lda TiRow,x
        sta trow
        txa                     ; which words: line 0 the tagline, 1 the
        beq .w                  ; chart (2 if chosen), 2 the picture (3-6),
        cmp #3                  ; 3 the footer (7)
        beq .foot
        cmp #2
        beq .pic
        lda tsel                ; the chart: 1, or 2 if chosen
        eor #1
        clc
        adc #1
        bne .w
.pic    lda picture             ; the picture: 3 + 2 * flicker + chosen
        asl
        ora tsel
        clc
        adc #3
        bne .w
.foot   lda #7
.w      tay
        lda TxLo,y
        sta tptr
        lda TxHi,y
        sta tptr+1
        lda #0
        ldy thalf
        beq .l
        lda #12
        clc
        adc tptr
        sta tptr
        bcc .n2
        inc tptr+1
.n2     lda #12
.l      sta tcol
        lda #12
        sta tlen
        txa
        pha
        jsr DrawStr
        pla
        tax
        lda thalf
        eor #1
        sta thalf
        bne .x                  ; the right half is next
        lda BitOf,x             ; the line is done
        eor #$FF
        and tdirty
        sta tdirty
.x      rts

BitOf   .byte 1, 2, 4, 8

; The words, 24 characters a line.
Tx0     .byte "THE SHIP IS THE SECURITY"
Tx1     .byte "  OPEN THE CHART        "
Tx2     .byte "> OPEN THE CHART        "
Tx3     .byte "  PICTURE: SCANLINES    "
Tx4     .byte "> PICTURE: SCANLINES    "
Tx5     .byte "  PICTURE: FLICKER      "
Tx6     .byte "> PICTURE: FLICKER      "
Tx7     .byte "M0 TEST ROM. NO GAME YET"
TxLo    .byte <Tx0, <Tx1, <Tx2, <Tx3, <Tx4, <Tx5, <Tx6, <Tx7
TxHi    .byte >Tx0, >Tx1, >Tx2, >Tx3, >Tx4, >Tx5, >Tx6, >Tx7

        include "title_pic.inc"
        IF NZONES != TI_ZONES
            ECHO "title_zp.inc's TI_ZONES must be", NZONES
            ERR
        ENDIF
