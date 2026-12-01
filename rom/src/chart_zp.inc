; The chart room's variables. The kernel reads the first block.
ckvec   ds 2                    ; the kernel's first line: CkColE or CkColO
ckptr   ds 2                    ; the current sector row's block of stores
ckcnt   ds 1                    ; colour lines left in the sector row
ckrow   ds 1                    ; the next sector row, 1-8; 8 ends the map
cksidx  ds 1                    ; symbol line index in the bank, 27 down to 0
ckc0    ds 1                    ; the three colour levels: 0 (A),
ckc1    ds 1                    ; 1 (X)
ckc2    ds 1                    ; 2 (Y)
; for the copy and patch routines in the fixed slice
ckcs    ds 1                    ; the slice to copy from
ckcb    ds 1                    ; the RAM bank to copy to
ckcsrc  ds 2
ckcdst  ds 2
ckcn    ds 1                    ; how many bytes
; the room's own
ckready ds 1                    ; 1 once the RAM holds the kernel
ckstep  ds 1                    ; the setting up still to do: copy, rows
ckspell ds 1                    ; this spell: 0 before the picture, 1 after
cursor  ds 1                    ; the cursor's sector, y * 8 + x
blink   ds 1                    ; 1 while the cursor's corners show
pdirty  ds 4                    ; sector pairs to draw again: bit q, q = y * 4 + x / 2
ldirty  ds 1                    ; bit 0 line 1, bit 1 line 2, to draw again
lhalf   ds 1                    ; the half of the line drawn next
lbuilt  ds 1                    ; 1 once buf holds the line being drawn
msg     ds 1                    ; line 1 shows this message, or 0: the sector
cpair   ds 1                    ; the pair being drawn: p, 0-3
crow    ds 1                    ; and its sector row, 0-7
ic0     ds 1                    ; its icons' offsets in Icons
ic1     ds 1
buf     ds 24                   ; a pair's 21 bytes, or a line of text
ckop    = buf                   ; a sector row's eight store opcodes
