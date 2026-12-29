; Sound (M7; decisions G): short effects on channel 0, a note at a time.
;
; An effect is a run of notes in SndData, four bytes each: the tone (AUDC),
; the pitch (AUDF, lower is higher), the volume (AUDV) and how many frames,
; then $FF. Its id is its offset in SndData; 0 is quiet. A room calls Snd
; (the fixed slice) with Y = an effect to start one, or Y = $FF once a
; frame, before any unit of its work, to play it. SND_CARD over an ending plays the
; win or the loss instead. The state is two bytes of RAM bank SNDB: where
; in SndData the next note is (0: quiet), and the frames left of this one.
; tptr, the kit's text pointer, holds it here (SPOS, SLEFT) and is put
; back, so a room may start a sound in the middle of its work.

SPOS    = tptr                  ; the state, as RamLoad brings it: two bytes
SLEFT   = tptr+1                ; side by side

; Sound: Y = an effect, or $FF: the frame's tick.
        SUBROUTINE
Sound   lda SPOS
        pha
        lda SLEFT
        pha
        tya
        bmi .tick
        jsr SndPlay
        jmp .back
.tick   jsr DiffSwitch
        jsr SndTick
.back   pla
        sta SLEFT
        pla
        sta SPOS
        rts

; DiffSwitch: live left difficulty switch (SWCHB bit 6) toggles the display
; mode between scanlines and flicker across all rooms (decisions 31).
; picture: bit 7 initialized, bit 6 last SWCHB & $40, bit 0 mode (0/1).
        SUBROUTINE
DiffSwitch
        lda SWCHB
        and #$40
        bit picture
        bpl .init               ; first frame: latch switch without flipping
        eor picture
        and #$40
        beq .x                  ; unchanged
        lda picture
        eor #$41                ; flip latched bit 6 and display bit 0
        sta picture
        lda room
        cmp #ROOM_CHART
        beq .x                  ; chart kernel always flickers its symbols
        lda picture
        and #1
        sta flicker
        rts
.init   ora #$80
        ora picture
        sta picture
.x      rts

; SndPlay: Y = an effect: it starts with the next frame's tick.
        SUBROUTINE
SndPlay cpy #SND_CARD           ; a card over an ending: how it ended
        bne .p
        lda over
        beq .p
        ldy #SND_WIN
        cmp #END_PAID
        beq .p
        ldy #SND_LOSE
.p      sty SPOS
        lda #0
        sta SLEFT
        jmp SndSave

        SUBROUTINE
SndTick lda #SND_POS            ; the state into SPOS, SLEFT
        sta ckcsrc
        lda #>$F000
        sta ckcsrc+1
        lda #SPOS
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #2
        sta ckcn
        lda #SNDB
        sta ckcb
        jsr RamLoad
        ldx SPOS
        beq .quiet
        lda SLEFT                ; this note's frames left
        beq .next
        dec SLEFT
        jmp .save
.next   lda SndData,x           ; the next note
        cmp #$FF
        beq .end
        sta AUDC0
        lda SndData+1,x
        sta AUDF0
        lda SndData+2,x
        sta AUDV0
        lda SndData+3,x
        sta SLEFT
        txa
        clc
        adc #4
        sta SPOS
        jmp .save
.end    lda #0
        sta SPOS
        sta AUDV0
        beq .save
.quiet  lda #0
        sta AUDV0
        rts
.save
SndSave lda #SPOS
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #<($F400+SND_POS)
        sta ckcdst
        lda #>($F400+SND_POS)
        sta ckcdst+1
        lda #2
        sta ckcn
        lda #SNDB
        sta ckcb
        jmp CkCopy

; The effects. SndData's first byte is not used, so 0 can mean quiet.
SndData .byte $FF
SND_FLY = * - SndData           ; a short rush of engine noise
        .byte 8, 10, 4, 2,  8, 14, 3, 2,  8, 18, 2, 3,  $FF
SND_DOCK = * - SndData          ; a two-note chime
        .byte 4, 19, 6, 5,  4, 14, 6, 10,  $FF
SND_CARD = * - SndData          ; three notes rising: something has happened
        .byte 12, 19, 5, 4,  12, 15, 5, 4,  12, 12, 6, 8,  $FF
SND_CASH = * - SndData          ; credits changing hands
        .byte 4, 8, 5, 2,  4, 6, 5, 4,  $FF
SND_WIN = * - SndData           ; the ship is yours
        .byte 12, 19, 7, 6,  12, 15, 7, 6,  12, 12, 7, 6,  12, 9, 8, 20,  $FF
SND_LOSE = * - SndData          ; it is not
        .byte 12, 12, 6, 8,  12, 15, 6, 8,  12, 19, 6, 8,  12, 24, 5, 20,  $FF
SND_TITLE = * - SndData         ; setting sail
        .byte 12, 24, 5, 6,  12, 19, 5, 6,  12, 15, 5, 6,  12, 12, 6, 14,  $FF
        IF * - SndData > 255
            ECHO "SndData is longer than a byte can point into"
            ERR
        ENDIF
