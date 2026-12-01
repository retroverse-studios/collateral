; The port room's variables: 23 bytes, every one of them needed.
pport   ds 1                    ; the port, 0-8
psel    ds 1                    ; the chosen item, 0-6
pitem   ds 7                    ; the items, in order, ending with IT_LEAVE
pamt    ds 1                    ; the chosen item's amount: signed for goods
poffs   ds 3                    ; the port's three prices' drift, from the ledger
pshort  ds 1                    ; its shortage, from the ledger
pjob    ds 5                    ; its board's job, from the ledger
plines  ds 2                    ; lines to draw again: bit k of the 16, lines 0-9
phalf   ds 1                    ; the half of the line drawn next
pbuilt  ds 1                    ; 1 once buf holds the line being drawn
