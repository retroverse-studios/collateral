; The chart room's variables. The kernel reads the first block.
ckvec   ds 2                    ; the kernel's first line: CkColE or CkColO
ckptr   ds 2                    ; the current sector row's block of stores
ckcnt   ds 1                    ; colour lines left in the sector row
ckrow   ds 1                    ; the next sector row, 1-8; 8 ends the map
cksidx  ds 1                    ; symbol line index in the bank, 27 down to 0
ckc0    ds 1                    ; the three colour levels: 0 (A),
ckc1    ds 1                    ; 1 (X)
ckc2    ds 1                    ; 2 (Y)
; the room's own
ckstep  ds 1                    ; the setting up still to do: copy, rows
cursor  ds 1                    ; the cursor's sector, y * 8 + x
rsable  ds 1                    ; Sable's last reported sector, $FF none (M6). (The
                                ; cursor's corners show while frame's bit 4 is set.)
pdirty  ds 4                    ; sector pairs to draw again: bit q, q = y * 4 + x / 2
ldirty  ds 1                    ; bit 0 line 1, bit 1 line 2, to draw again
lstate  ds 1                    ; 0, or buf holds the line: 1 left half next, 2 right
msg     ds 1                    ; line 1 shows this message, or 0: the sector
tstage  ds 1                    ; TurnStep's stage: 0 when no turn is under way
nstep   = tstage                ; NewStep's stage: a new game and a turn never overlap
rpat    ds 1                    ; the patrol's last reported sector, $FF none
rpatk   ds 1                    ; how many turns old the report is
rwake   ds 1                    ; the Wake's last reported sector, $FF none
ckspell ds 1                    ; this spell: 0 before the picture, 1 after. Its own
                                ; byte: the turn's stages use all the kit's scratch
nwork   ds 1                    ; news work left: 12 the patrol's report, 11 the Wake's,
                                ; 10-9 the market's prices, 8-1 the overlay's rows; 0 none
ckop    = buf                   ; a sector row's eight store opcodes
; Scratch that lasts only one unit, in the kit's bytes that only its text
; routines use (never in the same unit):
cpair   = r0                    ; ChPair: the pair being drawn, p 0-3
crow    = r1                    ; and its sector row, 0-7
ic0     = mw                    ; its icons' offsets in Icons
ic1     = mw+1
tport   = r2                    ; the rules: a port
