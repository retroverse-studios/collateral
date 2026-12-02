; The title's variables. zc is read by the kernel in the fixed slice.
TI_ZONES        = 30            ; tools/zones.py: the card's zones too
zc      ds TI_ZONES             ; each zone's colour this frame
tsel    ds 1                    ; the chosen entry: 0 set sail, 1 the level, 2 the picture
tstep   ds 1                    ; columns of the picture copied, 0-12
tdirty  ds 1                    ; lines of words still to draw: bit n is line n
thalf   ds 1                    ; which half of that line is next: 0 left, 1 right
tseed   ds 2                    ; counts frames: the seed when the player sets sail
tlog    ds 1                    ; bit 7: typing a ship's log; bit 6: the last was refused;
                                ; bits 0-1, the first entry: 0 SET SAIL, 2 FROM THE LOG
tcur    ds 1                    ; typing a log: which character, 0-18
tbuf    ds 12                   ; half a line of the log, or its caret
