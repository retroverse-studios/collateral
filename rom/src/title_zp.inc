; The title's variables. zc is read by the kernel in the fixed slice.
TI_ZONES        = 30            ; tools/zones.py: the card's zones too
zc      ds TI_ZONES             ; each zone's colour this frame
tsel    ds 1                    ; the chosen entry: 0 set sail, 1 the level, 2 the picture
tstep   ds 1                    ; columns of the picture copied, 0-12
tdirty  ds 1                    ; lines of words still to draw: bit n is line n
thalf   ds 1                    ; which half of that line is next: 0 left, 1 right
tshine  ds 1                    ; counts frames for the shine down the logo
tseed   ds 2                    ; counts frames: the seed when the player sets sail
