; The card room's variables, from GAMEZP_END as the title's are: the kernel
; (TitleKern) reads the zones' colours at zc. The card room has no buf: a
; FarCall that writes buf (GmEnd, EvEnds) writes over the zones' colours,
; which are put back before they show.
zc      ds N_ZONES              ; each zone's colour (tools/zones.py)
ccard   ds 1                    ; the card, or $80 + the ending
csel    ds 1                    ; the answer chosen: 0 left, 1 right, $FF none yet
cstep   ds 1                    ; the drawing: see CardWork
cfl     ds 1                    ; the story flags, from the ledger and back
ctr     ds 1                    ; the crew's trust, 2 bits each
cgo     ds 1                    ; who has gone, a bit each
cpic    ds 1                    ; the picture
cfl2    ds 1                    ; the story flags 8-15: what the world remembers
cbuf    ds 12                   ; half a line of words, or an answer's effects
