; The rules of a turn that run after the player's action, in the model's
; order (model/game.py, _end_turn). In the game's slice, by FarCall. M2 has
; the interest; the patrol and the world come with M3 and M4.

; GmTurnEnd: the rest of the turn, before the turn counter moves on.
        SUBROUTINE
GmTurnEnd
        ; interest on a turn that is a multiple of INTEREST_EVERY:
        ; owed += owed // 50, rounded down
        lda turn
.m      sec
        sbc #INTEREST_EVERY
        beq .due
        bcs .m
        rts
.due    lda owed
        sta pSL
        lda owed+1
        sta pSH
        lda #0
        sta t0                  ; the quotient: under 256 while owed < 12,800
.d      lda pSL
        sec
        sbc #50
        tax
        lda pSH
        sbc #0
        bcc .add
        sta pSH
        stx pSL
        inc t0
        bne .d
.add    lda owed
        clc
        adc t0
        sta owed
        bcc .x
        inc owed+1
.x      rts
