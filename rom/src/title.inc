; The title, room 0, in place of the kit's menu.
;
; The logo, a rule, the ship among stars, a line of words and three
; entries: SET SAIL, the level and the picture. The picture comes from tools/title.py, a column a unit; the
; words are the kit's font. Every row has its zone's colour (the kernel is
; TitleKern, in the fixed slice), and the room changes the colours: a shine
; runs down the logo every two seconds, and the chosen entry is gold.
;
; Up and down choose. Fire on SET SAIL starts a game, seeded by the frames
; counted since power on; fire on the level steps NORMAL, HARD, EASY; fire
; on the picture switches between scanlines and flicker, at once.
;
; Left and right on the first entry choose FROM THE SHIP'S LOG instead
; (decisions N). Fire on it types a log's code: the code where the tagline
; was, a caret under the character being typed. Left and right move the
; caret, up and down change the character, fire sails from the code, RESET
; goes back. The chart reads the code (log.inc); a code it refuses comes
; back here, saying so. The code typed is kept in RAM bank LOGB.

TI_LINES        = 4             ; the tagline and the three entries
SEL_COL         = $1E           ; the chosen entry: gold
SHINE_COL       = $0E           ; the shine's middle row
Z_ENTRY         = 17            ; the first entry's zone

        SUBROUTINE
TitleInit
        lda picture             ; the chart forces flicker: put the choice back
        and #1
        sta flicker
        lda #0
        sta tstep
        sta tsel
        sta thalf
        sta tlog
        lda #%1111
        sta tdirty
        ldx #NZONES-1
.c      lda ZoneCol,x
        sta zc,x
        dex
        bpl .c
        ldy #0                  ; quiet: the RAM is anything at power on
        jsr Snd
        FAR LgTiInit, SL_LOG    ; a code the chart refused: back to typing it
        jmp TiLight

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
TitleWork
        tax                     ; set the flags from A
        bne .units
        lda flicker
        pha
        ldy #$FF                ; the sound: a frame of it (also polls SWCHB)
        jsr Snd
        pla
        cmp flicker
        beq .ns
        bit tlog
        bmi .ns                 ; do not overwrite the log-typing prompt
        lda #%1000
        jsr TiDirty
.ns     inc tseed
        bne .i
        inc tseed+1
.i      jsr TiInput
        jsr TiShine
.units  lda tstep
        cmp #12
        bcs .text
        TIME_LEFT 28            ; a column: about 1,650 cycles
        bcc .out
        ldx tstep               ; column x of the picture: TI_ROWS bytes
        lda TiColLo,x           ; into rows 0 to TI_ROWS-1
        sta ckcsrc
        lda TiColHi,x
        sta ckcsrc+1
        lda ColWLo,x
        clc
        adc #80-TI_ROWS         ; the index of row TI_ROWS-1
        sta ckcdst
        lda ColWHi,x
        adc #0
        sta ckcdst+1
        lda #SL_MENU
        sta ckcs
        lda #RAM_PIC
        sta ckcb
        lda #TI_ROWS
        sta ckcn
        jsr CkCopy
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
TiInput bit tlog
        bpl .menu
        FAR LgTiIn, SL_LOG      ; typing a log's code (log.inc)
        rts
.menu   lda joyNew              ; left or right on the first: how to start
        and #$C0
        beq .ud
        ldx tsel
        bne .ud
        asl                     ; right: carry
        lda tlog                ; SET SAIL, SAIL AGAIN, FROM THE LOG
        bcc .left
        adc #0                  ; + 1 (the carry)
        cmp #3
        bcc .got
        lda #0
        beq .got
.left   sbc #0                  ; - 1 (no carry)
        bpl .got
        lda #2
.got    cmp #1                  ; SAIL AGAIN only once a game has been played
        bne .set
        ldx seed
        bne .set
        ldx seed+1
        bne .set
        lda tlog                ; none: on past it
        eor #2
.set    sta tlog
        lda #%0010
        jsr TiDirty
.ud     lda joyNew
        and #$30                ; up or down: another entry
        beq .nf
        ldx tsel
        lda LineBit+1,x         ; the old entry's line
        jsr TiDirty
        lda joyNew
        and #$10
        bne .up
        inx                     ; down
        cpx #3
        bcc .s
        ldx #0
        beq .s
.up     dex
        bpl .s
        ldx #2
.s      stx tsel
        lda LineBit+1,x
        jsr TiDirty
        jsr TiLight
.nf     lda btnNew
        bpl .x                  ; fire
        ldx tsel
        bne .lv
        lda tlog                ; from the log: type its code
        beq .sail
        cmp #1
        beq .again
        FAR LgTiGo, SL_LOG
        rts
.sail   lda tseed               ; set sail: a new game from this seed
        sta seed
        lda tseed+1
        sta seed+1
.again  ldy #SND_TITLE
        jsr Snd
        lda #$FF                ; or again from the last one's
        sta over
        lda #ROOM_CHART
        sta nextroom
        rts
.lv     dex
        bne .pic
        ldx level               ; NORMAL, HARD, EASY, round again
        inx
        cpx #3
        bcc .l
        ldx #0
.l      stx level
        lda #%0100
        jmp TiDirty
.pic    lda picture
        eor #1
        sta picture
        and #1
        sta flicker             ; from the next frame
        lda #%1000
        jmp TiDirty
.x      rts

LineBit .byte 1, 2, 4, 8

; TiDirty: A = lines to draw again. Any line half drawn starts again.
        SUBROUTINE
TiDirty ora tdirty
        sta tdirty
        lda #0
        sta thalf
        rts

; TiLight: the chosen entry gold, the others grey. The card's zones cut
; the second and third entries in two (tools/zones.py).
        SUBROUTINE
TiLight lda ZoneCol+Z_ENTRY
        sta zc+Z_ENTRY
        sta zc+Z_ENTRY+1
        sta zc+Z_ENTRY+2
        sta zc+28
        sta zc+29
        ldx tsel
        lda #SEL_COL
        sta zc+Z_ENTRY,x
        ldy TiZ2,x
        sta zc,y
        rts

TiZ2    .byte 17, 28, 29        ; each entry's second zone (tools/zones.py)

; TiShine: the logo's colours, with a white row running down it for 22
; frames in every 128, its neighbours at their hue's brightest.
        SUBROUTINE
TiShine lda frame               ; the kit's count of frames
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
        bit tlog
        bpl .menu
        stx tcol                ; the line: FarCall takes X for itself
        FAR LgTiLine, SL_LOG
        rts
.menu   txa                     ; which words: line 0 the tagline; 1 set
        beq .w                  ; sail (1-2); 2 the level (3-8); 3 the
        sta t0                  ; picture (9-12). 2 each: chosen or not
        dec t0                  ; the line's entry
        ldy #0
        lda tsel
        cmp t0
        bne .c
        iny                     ; chosen: the form with the arrow
.c      sty mb
        cpx #2
        beq .lev
        bcs .pic
        lda tlog                ; set sail (1-2), again (15-16), from the log (13-14)
        tay
        lda TiStart,y
        bne .add
.lev    lda level               ; 3 + 2 * level
        asl
        adc #3                  ; carry is clear after asl of 0-2
        bne .add
.pic    lda picture             ; 9 + 2 * (picture & 1)
        and #1
        asl
        adc #9
.add    clc
        adc mb
.w      tay
        lda TxLo,y
        sta tptr
        lda TxHi,y
        sta tptr+1
        lda #0
        ldy thalf
        beq .l
        cpx #1                  ; SAIL AGAIN's right half: the seed
        bne .r
        ldy tlog
        cpy #1
        bne .r
        jsr TiSeed
        lda #12
        bne .l
.r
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
TiStart .byte 1, 15, 13

; TiSeed: ": SEED 3F2A " in tbuf, from tptr there.
        SUBROUTINE
TiSeed  ldy #11
.c      lda TiSeedW,y
        sta tbuf,y
        dey
        bpl .c
        lda seed+1
        ldy #7
        jsr .hex
        lda seed
        ldy #9
        jsr .hex
        lda #tbuf
        sta tptr
        lda #0
        sta tptr+1
        rts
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
        adc #"A"-"0"-11
.dn     adc #"0"
        sta tbuf,y
        iny
        rts

TiSeedW .byte ": SEED      "

; The words, 24 characters a line: the tagline, then each entry as it
; looks not chosen and chosen.
Tx0     .byte "THE SHIP IS THE SECURITY"
Tx1     .byte "  SET SAIL              "
Tx2     .byte "> SET SAIL              "
Tx3     .byte "  LEVEL: NORMAL         "
Tx4     .byte "> LEVEL: NORMAL         "
Tx5     .byte "  LEVEL: HARD           "
Tx6     .byte "> LEVEL: HARD           "
Tx7     .byte "  LEVEL: EASY           "
Tx8     .byte "> LEVEL: EASY           "
Tx9     .byte "  PICTURE: SCANLINES    "
Tx10    .byte "> PICTURE: SCANLINES    "
Tx11    .byte "  PICTURE: FLICKER      "
Tx12    .byte "> PICTURE: FLICKER      "
Tx13    .byte "  FROM THE SHIP'S LOG   "
Tx14    .byte "> FROM THE SHIP'S LOG   "
Tx15    .byte "  SAIL AGAIN            "
Tx16    .byte "> SAIL AGAIN            "
TxLo    .byte <Tx0, <Tx1, <Tx2, <Tx3, <Tx4, <Tx5, <Tx6, <Tx7, <Tx8, <Tx9, <Tx10, <Tx11, <Tx12, <Tx13, <Tx14, <Tx15, <Tx16
TxHi    .byte >Tx0, >Tx1, >Tx2, >Tx3, >Tx4, >Tx5, >Tx6, >Tx7, >Tx8, >Tx9, >Tx10, >Tx11, >Tx12, >Tx13, >Tx14, >Tx15, >Tx16


        include "title_pic.inc"
        IF NZONES != TI_ZONES
            ECHO "title_zp.inc's TI_ZONES must be", NZONES
            ERR
        ENDIF
