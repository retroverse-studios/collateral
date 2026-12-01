; The chart: the game's home screen (spec, "The chart"). M2: the map, the
; cursor, flying, fuel and the turn, and the two lines of text.
;
; The kernel is the test ROM's (ck_image.inc): it runs from RAM banks A and
; B and paints each sector its colour level. The symbols live in the same
; banks, and this room draws them there: two sectors share three bytes, so
; it draws a pair at a time (ChPair), into a buffer in zero page, then
; copies the buffer into the bank with the fixed slice's CkCopy.
;
; The stick moves the cursor a sector a push. Fire flies the ship to the
; cursor's sector if it is next door, or waits a turn on the ship's own.

; FAR Label: jsr to Label in the game's slice, through the fixed slice.
        MAC FAR
        lda #<{1}
        sta fvec
        lda #>{1}
        sta fvec+1
        lda #SL_GAME
        jsr FarCall
        ENDM

CK_PATCH        = 32            ; ckstep 0-31: copying the kernel
CK_DONE         = 40            ; 32-39: a sector row's colour levels each
PAIR_TICKS      = 33            ; a pair: measured at most 30.8 ticks
BUILD_TICKS     = 34            ; building a line of text in buf: 31.1 measured
NEW_TICKS       = 20            ; a piece of a new game: 17.2 measured

        SUBROUTINE
ChartInit
        lda #1                  ; the kernel's symbols flicker
        sta flicker
        lda over
        cmp #$FF                ; the title asks for a new game: NewStep,
        bne .k                  ; in the work, deals the rest
        lda #START_SEC
        sta ship
.k      lda #0
        sta ckready
        sta ckstep
        sta blink
        sta lhalf
        sta lbuilt
        sta msg
        lda #$FF
        sta pdirty
        sta pdirty+1
        sta pdirty+2
        sta pdirty+3
        lda #3
        sta ldirty
        lda ship
        sta cursor
        lda over                ; a game already over says so
        beq .x
        bmi .x
        clc
        adc #MSG_STRANDED-1
        sta msg
.x      rts

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
ChartWork
        sta ckspell
.new    lda over                ; a new game first
        cmp #$FF
        bne .go
        TIME_LEFT NEW_TICKS
        bcc .go
        FAR NewStep
        jmp .new
.go     lda ckspell             ; set the flags
        bne .units
        lda ckready             ; before the picture, once ready: the
        beq .units              ; kernel's set-up first, while time is sure
        jsr CkFrame
        lda ckstep
        cmp #CK_DONE
        bcc .units
        jsr ChInput
        jsr ChBlink
.units  lda ckstep
        cmp #CK_DONE
        bcs .pairs
        cmp #CK_PATCH
        bcs .patch
        TIME_LEFT 38            ; a copy: 35.4 ticks measured
        bcc .out
        jsr CkChunk
        inc ckstep
        jmp .units
.patch  TIME_LEFT 11            ; a row's levels: 8.7 ticks measured
        bcc .out
        jsr CkRow
        inc ckstep
        lda ckstep
        cmp #CK_DONE
        bne .units
        lda #1                  ; ready: if this is before the picture,
        sta ckready             ; set the kernel up now, inside this unit
        lda ckspell
        bne .units
        jsr CkFrame
        jmp .units
.pairs  lda lbuilt              ; a line half drawn owns buf: finish it
        bne .text
        lda over                ; no icons until the game is dealt
        cmp #$FF
        beq .out
        lda pdirty
        ora pdirty+1
        ora pdirty+2
        ora pdirty+3
        beq .text
        TIME_LEFT PAIR_TICKS
        bcc .out
        jsr ChPair
        jmp .pairs
.text   lda ldirty
        beq .out
        lda lbuilt
        bne .draw
        TIME_LEFT BUILD_TICKS
        bcc .out
        jsr ChBuild
        jmp .text
.draw   TIME_LEFT TEXT_TICKS+2
        bcc .out
        jsr ChLine
        jmp .pairs
.out    rts

; ------------------------------------------------------------------ input
        SUBROUTINE
ChInput lda btnNew
        lsr                     ; RESET: back to the title
        bcc .r
        lda #0
        sta nextroom
        rts
.r      lda over
        beq .play
        lda btnNew              ; the game is over: fire for the title
        bpl .x
        lda #0
        sta nextroom
.x      rts
.play   lda joyNew
        and #$F0
        beq .fire
        jsr ChMove
.fire   lda btnNew
        bpl .x
        jmp ChFire

; ChMove: A = the stick's new pushes. One direction a push: right, left,
; down, up, in that order.
        SUBROUTINE
ChMove  ldx cursor
        asl
        bcc .nr
        txa
        and #7
        cmp #7
        beq .no
        inx
        bne .go
.nr     asl
        bcc .nl
        txa
        and #7
        beq .no
        dex
        jmp .go
.nl     asl
        bcc .nd
        cpx #56
        bcs .no
        txa
        adc #8                  ; carry is clear
        tax
        bne .go
.nd     cpx #8                  ; up
        bcc .no
        txa
        sbc #8                  ; carry is set
        tax
.go     lda cursor
        jsr ChMark
        stx cursor
        txa
        jsr ChMark
        lda #0
        sta msg
        lda #1
        jmp ChDirty
.no     rts

; ChFire: fly to the cursor's sector, wait on the ship's own, or say why not.
        SUBROUTINE
ChFire  lda cursor
        cmp ship
        bne .away
        tax
        lda SecKind,x
        bmi .port
        jmp ChTurn              ; wait a turn
.port   lda #MSG_PORT           ; docking is M3
        bne .say
.away   sec
        sbc ship                ; the cursor less the ship
        cmp #8
        beq .next
        cmp #$F8
        beq .next
        cmp #1
        bne .left
        lda cursor              ; one right, unless it wrapped to a new row
        and #7
        bne .next
        beq .far
.left   cmp #$FF
        bne .far
        lda ship
        and #7
        bne .next
.far    lda #MSG_REACH
.say    sta msg
        lda #1
        jmp ChDirty
.next   ldx cursor              ; the fuel it costs
        lda SecLevel,x          ; the Choir is the only level 1 on the map
        beq .one
        lda #CHOIR_FUEL
        bne .c
.one    lda #1
.c      sta t0
        lda fuel
        cmp t0
        bcs .fly
        lda #MSG_FUEL
        bne .say
.fly    sbc t0                  ; carry is set
        sta fuel
        lda ship
        jsr ChMark
        lda cursor
        sta ship
        jsr ChMark
        ; the hull's coin in the Choir is M3's, with the world's coins
        ; fall into ChTurn

; ChTurn: the rest of the turn, then the endings, in the model's order.
        SUBROUTINE
ChTurn  FAR GmTurnEnd
        inc turn
        lda #0
        sta msg
        lda #3
        jsr ChDirty
        lda fuel                ; stranded: no fuel, and no port to buy it at
        bne .seize
        ldx ship
        lda SecKind,x
        bmi .seize
        lda #1
        bne .end
.seize  lda turn
        cmp #LOAN_TURNS+1
        bcc .x
        lda #2
.end    sta over
        clc
        adc #MSG_STRANDED-1
        sta msg
.x      rts

; ChMark: A = a sector. Its pair is to be drawn again. X is kept.
        SUBROUTINE
ChMark  sta t0
        txa
        pha
        lda t0
        and #6
        lsr                     ; x / 2
        sta mb
        lda t0
        lsr
        and #$FC                ; y * 4 (y * 8 / 2)
        ora mb                  ; q
        tax
        and #7
        tay
        txa
        lsr
        lsr
        lsr
        tax
        lda pdirty,x
        ora ChBit,y
        sta pdirty,x
        pla
        tax
        ldy #0
        rts

ChBit   .byte 1, 2, 4, 8, 16, 32, 64, 128

; ChDirty: A = lines to draw again. A line half drawn starts again.
        SUBROUTINE
ChDirty ora ldirty
        sta ldirty
        lda #0
        sta lhalf
        sta lbuilt
        rts

; ChBlink: the cursor's corners show for 16 frames in 32.
        SUBROUTINE
ChBlink lda frame
        and #15
        bne .x
        lda blink
        eor #1
        sta blink
        lda cursor
        jmp ChMark
.x      rts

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
        eor ChBit,y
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
        lda blink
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
        lda #SL_CHART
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

; ChIcon: A = a sector. Returns the offset in Icons of its even form.
        SUBROUTINE
ChIcon  tax
        ldy #ICON_SHIP
        cpx ship
        beq .y
        ldy #ICON_BLANK
        lda SecKind,x
        beq .y
        ldy #ICON_PORT
        asl
        bcs .y                  ; a port
        and #6                  ; a lamp: its number * 2
        lsr
        tax
        lda ChBit,x
        ldy #ICON_DARK
        and lamps
        beq .y
        ldy #ICON_LAMP
.y      lda IconOf,y
        rts

; ChBuild: the lowest dirty line of text, built into buf.
        SUBROUTINE
ChBuild lda ldirty
        lsr
        bcc .two
        FAR GmLine1
        jmp .b
.two    FAR GmLine2
.b      lda #1
        sta lbuilt
        rts

; ChLine: half of the lowest dirty line, from buf.
        SUBROUTINE
ChLine  lda ldirty
        lsr
        bcc .two
        lda #ST_ROW
        ldx #1
        bne .draw
.two    lda #KN_ROW
        ldx #2
.draw   sta trow
        lda lhalf
        beq .h
        lda #12
.h      sta tcol
        clc
        adc #buf
        sta tptr
        lda #0
        sta tptr+1
        lda #12
        sta tlen
        txa
        pha
        jsr DrawStr
        pla
        ldx lhalf
        bne .done
        inc lhalf
        rts
.done   eor ldirty
        sta ldirty
        lda #0
        sta lhalf
        sta lbuilt
        rts

; ------------------------------------------------------------------ the kernel
; What the kernel needs each frame: run first in the spell before the
; picture, or by the unit that makes the room ready.
        SUBROUTINE
CkFrame lda frame
        lsr
        bcs .odd
        lda #<CkColE
        sta ckvec
        lda #>CkColE
        sta ckvec+1
        lda #<CkBE0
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
        lda #COL_SAFE
        sta ckc0
        lda #COL_CHOIR
        sta ckc1
        lda #COL_DANGER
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

COL_SAFE        = $C4           ; rough NTSC guesses, to be judged on a set
COL_CHOIR       = $26
COL_DANGER      = $44

; One piece of the copy: ckstep 0-15 into bank A, 16-31 into bank B, both
; from the image in slice SL_CKA. The symbols start blank.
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
        lda #64
        sta ckcn
        lda #BANK_A
        ldx ckstep
        cpx #16
        bcc .go
        lda #BANK_B
.go     sta ckcb
        jmp CkCopy

ChunkLo .byte 0, 64, 128, 192

; One sector row's colour levels: ckstep - CK_PATCH is the row.
        SUBROUTINE
CkRow   lda ckstep
        sec
        sbc #CK_PATCH
        pha
        asl
        asl
        asl                     ; row * 8
        tay
        ldx #0
.l      lda SecLevel,y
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

        include "map_chart.inc"
