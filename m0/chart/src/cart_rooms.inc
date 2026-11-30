; The rooms: the kit's menu, and the chart test.
RoomSlice  .byte SL_MENU, SL_CHART
RoomInitLo .byte <(MenuInit-1), <(ChartInit-1)
RoomInitHi .byte >(MenuInit-1), >(ChartInit-1)
RoomWorkLo .byte <(MenuWork-1), <(ChartWork-1)
RoomWorkHi .byte >(MenuWork-1), >(ChartWork-1)
RoomKernLo .byte 0, <(ChartKern-1)
RoomKernHi .byte 0, >(ChartKern-1)
