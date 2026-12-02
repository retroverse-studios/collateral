; Sable's helpers, laid down in each of Sable's two slices with its own
; prefix (Sb in slice 17, Sx in slice 18): FarCall reaches one slice deep,
; so each slice keeps its own copy. sable.inc and sable_act.inc.
; SBPEEK: SbPeek written in place, a level less on the stack: A = an offset
; in the window, Y = its page, X = a RAM bank; the byte in A.
        MAC SBPEEK
        sta ckcsrc
        stx ckcb
        tya
        clc
        adc #>$F000
        sta ckcsrc+1
        lda #tlen
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #1
        sta ckcn
        jsr RamLoad
        lda tlen
        ENDM

        MAC SBLIB
; {1}LedLoad: A = a ledger offset, X = how many, Y = where in zero page.
; {1}LedSave: A = from where in zero page, X = the ledger offset, Y = how many.
        SUBROUTINE
{1}LedLoad
        sta ckcsrc
        stx ckcn
        sty ckcdst
        lda #>$F000
        sta ckcsrc+1
        lda #0
        sta ckcdst+1
        lda #LEDGER
        sta ckcb
        jmp RamLoad
{1}LedSave
        sta ckcsrc
        stx ckcdst
        sty ckcn
        lda #0
        sta ckcsrc+1
        lda #>$F400
        sta ckcdst+1
        lda #LEDGER
        sta ckcb
        jmp CkCopy

; {1}Peek: A = an offset, Y = its page, X = a RAM bank: the byte there, in A.
; {1}Poke: tlen = a byte, X = an offset, Y = its page, A = a RAM bank.
        SUBROUTINE
{1}Peek  sta ckcsrc
        stx ckcb
        tya
        clc
        adc #>$F000
        sta ckcsrc+1
        lda #tlen
        sta ckcdst
        lda #0
        sta ckcdst+1
        lda #1
        sta ckcn
        jsr RamLoad
        lda tlen
        rts
{1}Poke  sta ckcb
        stx ckcdst
        tya
        clc
        adc #>$F400
        sta ckcdst+1
        lda #tlen
        sta ckcsrc
        lda #0
        sta ckcsrc+1
        lda #1
        sta ckcn
        jmp CkCopy

; {1}PriceOf: X = a port, Y = a good, A = its drift (signed), tcol = the
; port's shortage (good * 64 + extra, or 0): the price (model/game.py,
; price_of): 0 if it does not trade it, else max(1, base + drift) and the
; shortage's extra if it is for this good. Keeps t0, r0-r2.
        SUBROUTINE
{1}PriceOf
        sta mw
        stx mb
        txa
        asl
        adc mb
        sta mb
        tya
        clc
        adc mb
        tax
        lda {1}Base,x
        beq .x
        clc
        adc mw
        bmi .one                ; base is under 128: a negative sum is under 1
        bne .s
.one    lda #1
.s      sta mw
        lda tcol
        beq .y
        lsr
        lsr
        lsr
        lsr
        lsr
        lsr
        sty mb
        cmp mb
        bne .y
        lda tcol
        and #63
        clc
        adc mw
        rts
.y      lda mw
.x      rts

; {1}Known: X = a port, Y = a good: the price Sable knows (from SABB).
        SUBROUTINE
{1}Known stx mb
        tya
        asl
        asl
        asl
        sty t0+0
        adc t0
        adc mb
        ldy #0
        ldx #SABB
        jmp {1}Peek

; {1}Price: X = a port, Y = a good: its price now (the ledger).
        SUBROUTINE
{1}Price stx r1
        sty r2
        txa
        clc
        adc #L_SHORT
        ldy #0
        ldx #LEDGER
        SBPEEK                  ; (in place: the deepest calls come through here)
        sta tcol
        lda r1
        asl
        adc r1
        adc r2
        ldy #0
        ldx #LEDGER
        SBPEEK
        ldx r1
        ldy r2
        jmp {1}PriceOf

; {1}Mul8: pSL (a byte) * A: 16 bits in pDL. {1}Mul16: pSL (16 bits) * A:
; 24 bits in pSH, pSH+1, mw. Shift and add; uses t0, tptr, mb.
        SUBROUTINE
{1}Mul8  ldx #0
        stx pSL+1
        jsr {1}Mul16
        lda pSH
        sta pDL
        lda pSH+1
        sta pDL+1
        rts
{1}Mul16 sta t0
        lda #0
        sta pSH
        sta pSH+1
        sta mw
        sta mb
        lda pSL
        sta tptr
        lda pSL+1
        sta tptr+1
.l      lsr t0
        bcc .s
        lda pSH
        clc
        adc tptr
        sta pSH
        lda pSH+1
        adc tptr+1
        sta pSH+1
        lda mw
        adc mb
        sta mw
.s      asl tptr
        rol tptr+1
        rol mb
        lda t0
        bne .l
        rts

; {1}Job: X = a slot, 0-3: Sable's job there into SB_J. {1}JobSave: back.
; The slot is in SB_SLOT after.
        SUBROUTINE
{1}Job   jsr {1}Slot
        ldx #JOB_SIZE
        ldy #SB_J
        jmp {1}LedLoad          ; (a jump: the stack is short here)
{1}JobSave
        jsr {1}Slot
        tax
        lda #SB_J
        ldy #JOB_SIZE
        jmp {1}LedSave
{1}Slot  stx SB_SLOT                ; A = L_SCARGO + slot * 5
        txa
        asl
        asl
        adc SB_SLOT
        adc #L_SCARGO
        rts

; ------------------------------------------------------------------ the map
; {1}PortHere: X = the port in Sable's sector, or $FF.
        SUBROUTINE
{1}PortHere
        ldx #N_PORTS-1
        lda ship
.f      cmp {1}PortSec,x
        beq .x
        dex
        bpl .f
.x      rts

; {1}Nearest: X = the nearest port (on a tie, the lower).
        SUBROUTINE
{1}Nearest
        lda #$FF
        sta tlen
        ldy #0
.p      sty mb
        lda {1}PortSec,y
        ldx ship
        jsr {1}Dist
        ldy mb
        cmp tlen
        bcs .n
        sta tlen
        sty trow
.n      iny
        cpy #N_PORTS
        bne .p
        ldx trow
        rts

; {1}Room: A = room in the hold.
        SUBROUTINE
{1}Room  lda upg
        lsr
        lda #HOLD_MAX
        bcc .s
        lda #HOLD_MAX+HOLD_UP
.s      sec
        sbc goods
        sbc goods+1
        sbc goods+2
        sbc cargo
        rts

; {1}DivNine: A = n: X = n / 9, Y = n mod 9.
        SUBROUTINE
{1}DivNine
        ldx #0
.d      cmp #9
        bcc .x
        sbc #9
        inx
        bne .d
.x      tay
        rts

; {1}Dist: A, X = two sectors: how many sectors apart. Uses pSL, pSH, t0.
        SUBROUTINE
{1}Dist  sta pSL
        stx pSH
        and #7
        sta t0
        txa
        and #7
        sec
        sbc t0
        bcs .x
        eor #$FF
        adc #1
.x      sta t0
        lda pSL
        lsr
        lsr
        lsr
        sta pSL
        lda pSH
        lsr
        lsr
        lsr
        sec
        sbc pSL
        bcs .y
        eor #$FF
        adc #1
.y      clc
        adc t0
        rts
        ENDM
