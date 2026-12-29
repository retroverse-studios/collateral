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

CK_PATCH        = 32            ; ckstep 0-31: copying the kernel
CK_DONE         = 40            ; 32-39: a sector row's colour levels each
PAIR_TICKS      = 35            ; a pair: measured at most 30.8 ticks, and a FarCall
BUILD_TICKS     = 34            ; building a line of text in buf: 31.1 measured
NEW_TICKS       = 37            ; a stage of a new game: 33.6 measured
TURN_TICKS      = 37            ; a stage of the world's turn: 33.8 measured
REPORT_TICKS    = 34            ; a report
OV_TICKS        = 40            ; a piece of the overlay

        SUBROUTINE
ChartInit
        lda #1                  ; the kernel's symbols flicker
        sta flicker
        lda over
        cmp #$FF                ; the title asks for a new game: NewStep,
        bne .k                  ; in the work, deals the rest
        lda #START_SEC
        sta ship
        lda #0
        sta nstep
.k      lda docked              ; not on the way into the port
        and #1
        sta docked
        lda #0
        sta tstage
        sta ckstep
        sta lstate
        sta msg
        lda over                ; a card lit a lamp: the delay map again
        cmp #$FF                ; first (news.inc, NLamp)
        beq .nl
        lda #L_EV+L_RELAMP
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #tstage
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #1
        sta ckcn
        lda #LEDGER
        sta ckcb
        jsr RamLoad
        lda #msg                ; and the note cleared (msg is 0)
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+L_EV+L_RELAMP)
        sta ckcdst
        lda #>($F400+L_EV+L_RELAMP)
        sta ckcdst+1
        jsr CkCopy
.nl
        lda #$FF
        sta pdirty
        sta pdirty+1
        sta pdirty+2
        sta pdirty+3
        lda #3
        sta ldirty
        lda ship
        sta cursor
        lda #NW_REPORTS         ; the reports and the overlay, and no
        sta nwork               ; reports shown until then
        lda #$FF
        sta rpat
        sta rwake
        sta rsable
        FAR AutoClear, SL_AUTO
        rts

; A = 0 in the frame's first spell (input is fresh), 1 in the second.
        SUBROUTINE
ChartWork
        sta ckspell
        bne .new
        ldy #$FF                ; the sound: a frame of it
        jsr Snd
.new    lda over                ; a new game first
        cmp #$FF
        bne .go
        TIME_LEFT NEW_TICKS
        bcc .go
        lda nstep
        bne .ns
        FAR LogStart, SL_LOG    ; a code from the title: read it first
        tya
        bne .go
        lda nstep
.ns     cmp #32
        bcs .nh
        FAR NewStep, SL_RULES
        jmp .new
.nh     bne .h
        FAR LogApply, SL_LOG    ; the ship as the code has it, before the history
        tya
        bne .go
.h      FAR NewHist, SL_NEWS
        jmp .new
.go
ChGo    lda over                ; (nstep is tstage: none while dealing)
        cmp #$FF
        beq .go2
        lda tstage              ; then the rest of a turn
        beq .go2
        TIME_LEFT TURN_TICKS
        bcc .go2
        lda tstage
        cmp #1
        bne .r1
        FAR Patrol, SL_RULES
        jmp .go
.r1     cmp #17
        bcs .news
        FAR TurnStep, SL_RULES
        jmp .go
.news   cmp #EV_ENDS
        bcs .ev
        FAR NewsStep, SL_NEWS
        jmp .go
.ev     cmp #TS_LAMP
        bcs .lamp
        cmp #SB_START
        bcc .e
        jmp ChSable             ; Sable's turn, first (sable.inc)
.lamp   FAR NLamp, SL_NEWS      ; a card lit a lamp: the delay map again
        jmp .done
.e      FAR EvStep, SL_EVENTS   ; the endings, and a card
.done   lda tstage
        bne .go
        jsr ChTurnDone
.go2    lda ckspell             ; set the flags
        bne .units
        lda ckstep              ; before the picture, once ready: the
        cmp #CK_DONE            ; kernel's set-up first, while time is sure
        bcc .units
        jsr CkFrame
        lda ckstep
        cmp #CK_DONE
        bcc .units
        lda tstage              ; no input while a turn is under way
        bne .units
        jsr ChInput
        jsr ChBlink
        ; Autopilot: once the chart is settled and idle, advance any plotted course.
        lda over
        bne .units
        lda tstage
        ora nwork
        ora ldirty
        ora lstate
        ora pdirty
        ora pdirty+1
        ora pdirty+2
        ora pdirty+3
        bne .units
        TIME_LEFT 20
        bcc .units
        FAR AutoTick, SL_AUTO
        cpx #0
        beq .at_go
        stx msg
        lda #1
        jsr ChDirty
        jmp .units
.at_go  cpy #$FF
        beq .units
        tya
        jsr ChFlyTo
.units  lda ckstep
        cmp #CK_DONE
        bcs .pairs
        cmp #CK_PATCH
        bcs .patch
        TIME_LEFT 38            ; a copy: 35.4 ticks measured
        bcs .cp
        rts
.cp     jsr CkChunk
        inc ckstep
        jmp .units
.patch  TIME_LEFT 11            ; a row's levels: 8.7 ticks measured
        bcs .pt
        rts
.pt     jsr CkRow
        inc ckstep
        lda ckstep
        cmp #CK_DONE
        bne .units
        lda ckspell             ; ready: if this is before the picture,
                                ; set the kernel up now, inside this unit
        bne .units
        jsr CkFrame
        jmp .units
.pairs  lda tstage              ; the rules own buf while a turn is under way
        beq .p1
        rts
.p1
        lda lstate              ; a line half drawn owns buf: finish it
        bne .text
        lda over                ; no icons until the game is dealt
        cmp #$FF
        beq .out
        lda nwork               ; the reports, before the icons that show
        beq .pp                 ; them, then the overlay
        cmp #NW_OVERLAY+1
        bcc .ov
        TIME_LEFT REPORT_TICKS
        bcc .out
        jsr ChReport
        jmp .pairs
.ov     TIME_LEFT OV_TICKS
        bcc .out
        jsr ChOver
        jmp .pairs
.pp
        lda pdirty
        ora pdirty+1
        ora pdirty+2
        ora pdirty+3
        beq .text
        TIME_LEFT PAIR_TICKS
        bcc .o2
        FAR ChPair, SL_SYMS     ; (syms.inc)
        jmp .pairs
.o2     rts
.text   lda ldirty
        beq .out
        lda lstate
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
        FAR AutoClear, SL_AUTO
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
.play   lda btnNew              ; SELECT: the next overlay (KIT_KEEP_SELECT)
        and #2
        beq .nsel
        FAR AutoClear, SL_AUTO
        ldx ovl
        inx
        txa
        and #3
        sta ovl
        clc
        adc #MSG_OV0
        sta msg
        lda #1
        jsr ChDirty
        lda nwork               ; reports first if they are still to do
        bne .nsel
        lda #NW_OVERLAY
        sta nwork
.nsel   lda joyNew
        and #$F0
        beq .fire
        FAR AutoClear, SL_AUTO
        lda joyNew
        and #$F0
        jsr ChMove
.fire   lda btnNew
        bpl .x
        FAR AutoCancelIf, SL_AUTO
        cpy #0
        bne .x                  ; Fire cancelled an active course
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
.port   lda docked              ; docked: back into the port, no turn
        beq .dock
        lda #ROOM_PORT
        sta nextroom
        rts
.dock   lda #$81                ; docking is the turn; bit 7: into the
        sta docked              ; port room once the turn is done
        lda turn
        sta dturn
        ldy #SND_DOCK
        jsr Snd
        jmp ChTurn
.away   sec
        sbc ship                ; the cursor less the ship
        cmp #8
        beq .adj
        cmp #$F8
        beq .adj
        cmp #1
        bne .left
        lda cursor              ; one right, unless it wrapped to a new row
        and #7
        bne .adj
        beq .far
.left   cmp #$FF
        bne .far
        lda ship
        and #7
        bne .adj
.far    FAR AutoStart, SL_AUTO  ; plot a multi-sector course
        cpy #$FF
        bne .goY
        txa
        bne ChSay
.goY    tya
        jmp ChFlyTo
.adj    lda cursor
        ; fall into ChFlyTo

; ChFlyTo: A = adjacent sector to fly to. Checks fuel, deducts it, moves
; ship, plays engine cue, checks Choir hull coin, and starts the turn.
        SUBROUTINE
ChFlyTo sta r0
        tax                     ; the fuel it costs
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
ChSay   sta msg
        lda #1
        jmp ChDirty
.fly    sbc t0                  ; carry is set
        sta fuel
        lda #0
        sta docked
        ldy #SND_FLY
        jsr Snd
        lda ship
        jsr ChMark
        lda r0
        sta ship
        jsr ChMark
        ldx ship                ; into the Choir: a coin for the hull
        lda SecLevel,x
        beq ChTurn
        FAR ChoirCoin, SL_RULES
        ; fall into ChTurn

; ChTurn: the rest of the turn starts: Sable's, then the patrol's and the
; world's stages, in the work.
        SUBROUTINE
ChTurn  lda #SB_START
        sta tstage
        lda #0
        sta msg
        sta lstate              ; the rules will use buf
        rts

; ChSable: a stage of Sable's turn: its own slice's, or the Choir's coin in
; the rules'. Then back to ChartWork's stages.
        SUBROUTINE
ChSable cmp #SB_COIN             ; (Sable's code keeps clear of ckspell, pDH)
        bne .a
        FAR SbCoin, SL_RULES
        jmp .x
.a      cmp #SB_RUN2
        bne .s
        FAR SableAct, SL_SABLE2
        jmp .x
.s      FAR SableStep, SL_SABLE
.x      jmp ChGo

; ChTurnDone: the turn is over (EvStep has moved it on, checked the endings
; and drawn a card): the news to work out again, and both lines.
        SUBROUTINE
ChTurnDone
        lda #NW_REPORTS
        sta nwork
        lda #3
        jmp ChDirty

; ChReport: one report worked out, and the icons it moves marked.
        SUBROUTINE
ChReport
        lda rpat
        sta pSL
        lda rwake
        sta pSH
        lda rsable
        sta pDL
        FAR Report, SL_NEWS
        lda rpat
        cmp pSL
        beq .w
        jsr .mk
        lda pSL
        jsr .mk
.w      lda rsable
        cmp pDL
        beq .wk
        jsr .mk
        lda pDL
        jsr .mk
.wk     lda rwake
        cmp pSH
        beq .x
        jsr .mk
        lda pSH
.mk     cmp #$FF
        beq .x
        jmp ChMark
.x      rts

; ChOver: a piece of the overlay. nwork 10, 9: the market's prices; 8-1:
; row 8 - nwork's levels from the news slice, made into store opcodes and
; patched into the kernel.
        SUBROUTINE
ChOver  lda nwork
        cmp #9
        bcc .row
        FAR OvPrep, SL_NEWS
        rts
.row    FAR OverlayRow, SL_NEWS
        ldx #7
.m      ldy buf,x
        lda OpOf,y
        sta buf,x               ; (ckop is buf)
        dex
        bpl .m
        lda #8
        sec
        sbc nwork
        tax
        dec nwork
        jmp CkPatch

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
        sta lstate
        rts

; ChBlink: the cursor's corners show for 16 frames in 32.
        SUBROUTINE
ChBlink lda frame               ; they turn on or off as frame's bit 4 does
        and #15
        bne .x
        lda cursor
        jmp ChMark
.x      rts

; ChBuild: the lowest dirty line of text, built into buf.
        SUBROUTINE
ChBuild lda ldirty
        lsr
        bcc .two
        FAR GmLine1, SL_WORDS
        FAR NFact, SL_NEWS      ; and the overlay's fact, over its right end
        jmp .b
.two    FAR GmLine2, SL_WORDS
.b      lda #1
        sta lstate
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
        ldy lstate              ; 1: the left half, 2: the right
        lda HalfCol-1,y
        sta tcol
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
        ldx lstate
        cpx #2
        beq .done
        inc lstate
        rts
.done   eor ldirty
        sta ldirty
        lda #0
        sta lstate
        rts

HalfCol .byte 0, 12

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
        ldx ovl                 ; the overlay's three colours
        lda OvCol0,x
        sta ckc0
        lda OvCol1,x
        sta ckc1
        lda OvCol2,x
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

; Each overlay's colours, level 0 (dim), 1, 2 (bright): danger, news age,
; market, lamps. Rough NTSC guesses, to be judged on a set.
OvCol0  .byte $C4, $82, $04, $04
OvCol1  .byte $26, $86, $C6, $86
OvCol2  .byte $44, $AC, $1E, $1C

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
