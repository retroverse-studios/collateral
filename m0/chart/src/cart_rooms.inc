; The rooms: the title, and the chart test.
RoomSlice  .byte SL_MENU, SL_CHART
RoomInitLo .byte <(TitleInit-1), <(ChartInit-1)
RoomInitHi .byte >(TitleInit-1), >(ChartInit-1)
RoomWorkLo .byte <(TitleWork-1), <(ChartWork-1)
RoomWorkHi .byte >(TitleWork-1), >(ChartWork-1)
RoomKernLo .byte <(TitleKern-1), <(ChartKern-1)
RoomKernHi .byte >(TitleKern-1), >(ChartKern-1)
