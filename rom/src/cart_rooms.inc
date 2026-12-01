; The rooms: the title, and the chart.
RoomSlice  .byte SL_MENU, SL_CHART, SL_PORT
RoomInitLo .byte <(TitleInit-1), <(ChartInit-1), <(PortInit-1)
RoomInitHi .byte >(TitleInit-1), >(ChartInit-1), >(PortInit-1)
RoomWorkLo .byte <(TitleWork-1), <(ChartWork-1), <(PortWork-1)
RoomWorkHi .byte >(TitleWork-1), >(ChartWork-1), >(PortWork-1)
RoomKernLo .byte <(TitleKern-1), <(ChartKern-1), 0
RoomKernHi .byte >(TitleKern-1), >(ChartKern-1), 0
