; The rooms: the title, the chart, the port and the card. The card draws
; with the title's kernel: a colour a zone (tools/zones.py).
RoomSlice  .byte SL_MENU, SL_CHART, SL_PORT, SL_CARD
RoomInitLo .byte <(TitleInit-1), <(ChartInit-1), <(PortInit-1), <(CardInit-1)
RoomInitHi .byte >(TitleInit-1), >(ChartInit-1), >(PortInit-1), >(CardInit-1)
RoomWorkLo .byte <(TitleWork-1), <(ChartWork-1), <(PortWork-1), <(CardWork-1)
RoomWorkHi .byte >(TitleWork-1), >(ChartWork-1), >(PortWork-1), >(CardWork-1)
RoomKernLo .byte <(TitleKern-1), <(ChartKern-1), 0, <(TitleKern-1)
RoomKernHi .byte >(TitleKern-1), >(ChartKern-1), 0, >(TitleKern-1)
