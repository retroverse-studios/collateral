; A new game, and the seeded coin. In the chart room's slice: the world's
; turn will need the coin too. model/game.py's Game() is the reference, and
; the coins are drawn in its order.

; Rand8: the coin. Steps the 16-bit register 8 times (model/rng.py) and
; returns its low byte in A. X and Y are kept.
        SUBROUTINE
Rand8   tya
        pha
        ldy #8
.s      lsr rng+1
        ror rng
        bcc .n
        lda rng+1
        eor #$B4
        sta rng+1
.n      dey
        bne .s
        pla
        tay
        lda rng
        rts

; Below: A = n (1 to 31). Draws a coin b and returns (b * n) >> 8 in A,
; the model's below(n). Adds b to itself n times; uses t0 and t1. X is kept.
t1      = mb                    ; the kit's scratch
        SUBROUTINE
Below   sta t1
        jsr Rand8
        sta t0
        lda #0
        tay                     ; the product's low byte in A, high in Y
.a      clc
        adc t0
        bcc .n
        iny
.n      dec t1
        bne .a
        tya
        rts

; NewStep: a new game as Game(seed, level) starts one, a piece a call,
; while over is $FF: the state first, then the coins for the prices' drift
; 5 a call, then the lamps, the Wake and the patrol. Each call fits in 16
; ticks. Sets over to 0 when the game is ready.
NS_COINS        = 5
        SUBROUTINE
NewStep lda ncoin
        beq .start
        cmp #1
        beq .last
        ldx #NS_COINS
.c      jsr Rand8               ; a price's starting drift: kept in M3
        dec ncoin
        lda ncoin
        cmp #1
        beq .x
        dex
        bne .c
.x      rts
.start  lda seed
        ora seed+1
        bne .s
        inc seed                ; zero would lock the register: the model uses 1
.s      lda seed
        sta rng
        lda seed+1
        sta rng+1
        lda #START_SEC
        sta ship
        lda #FUEL_START
        sta fuel
        lda #HULL_START
        sta hull
        lda #<CREDIT_START
        sta credit
        lda #>CREDIT_START
        sta credit+1
        ldx level
        lda LoanLo,x
        sta owed
        lda LoanHi,x
        sta owed+1
        lda #1
        sta turn
        lda #N_TRADED+1
        sta ncoin
        rts
.last   lda #N_LAMPS-1          ; Lantern Row and one other lamp lit
        jsr Below
        tax
        lda #2
.l      dex
        bmi .lit
        asl
        bne .l
.lit    ora #1
        sta lamps
        lda #N_WAKE
        jsr Below
        tax
        lda WakeAt,x
        sta wake
        lda #BEAT_LEN-1
        jsr Below
        tax
        lda BeatAt,x
        sta patrol
        inx
        stx beati
        lda #0
        sta ncoin
        sta over
        rts
