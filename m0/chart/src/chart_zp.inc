; The chart room's variables. The kernel reads the first block.
ckvec   ds 2                    ; the kernel's first line: CkColE or CkColO
ckptr   ds 2                    ; the current sector row's block of stores
ckcnt   ds 1                    ; colour lines left in the sector row
ckrow   ds 1                    ; the next sector row, 1-8; 8 ends the map
cksidx  ds 1                    ; symbol line index in the bank, 27 down to 0
ckc0    ds 1                    ; the overlay's three colours: level 0 (A),
ckc1    ds 1                    ; level 1 (X)
ckc2    ds 1                    ; level 2 (Y)
; the room's own
ckready ds 1                    ; 1 once the RAM holds the kernel
ckstep  ds 1                    ; what is left to do: copy, patch, text
ckover  ds 1                    ; the overlay: 0 danger, 1 news age
ckspell ds 1                    ; this spell: 0 before the picture, 1 after
; for the copy and patch routines in the fixed slice
ckcs    ds 1                    ; the slice to copy from
ckcb    ds 1                    ; the RAM bank to copy to
ckcsrc  ds 2
ckcdst  ds 2
ckop    ds 8                    ; a sector row's eight store opcodes
