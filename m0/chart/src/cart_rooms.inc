; The rooms: the kit's menu, the chart test, and the picture's switch.
RoomSlice  .byte SL_MENU, SL_CHART, SL_MENU
RoomInitLo .byte <(CartMenuInit-1), <(ChartInit-1), <(PicInit-1)
RoomInitHi .byte >(CartMenuInit-1), >(ChartInit-1), >(PicInit-1)
RoomWorkLo .byte <(MenuWork-1), <(ChartWork-1), <(Return-1)
RoomWorkHi .byte >(MenuWork-1), >(ChartWork-1), >(Return-1)
RoomKernLo .byte 0, <(ChartKern-1), 0
RoomKernHi .byte 0, >(ChartKern-1), 0
