; Function Declarations
declare i32 @getint()
declare i32 @getch()
declare i32 @getarray(ptr)
declare float @getfloat()
declare i32 @getfarray(ptr)
declare void @putint(i32)
declare void @putch(i32)
declare void @putarray(i32, ptr)
declare void @putfloat(float)
declare void @putfarray(i32, ptr)
declare void @_sysy_starttime(i32)
declare void @_sysy_stoptime(i32)
declare void @llvm.memset.p0.i32(ptr, i8, i32, i1)

; Global Variable Declarations


; Function Definitions
define i32 @main()
{
Block0:
	%reg_9 = alloca [100 x i32]
	%reg_2 = call i32 @getint()
	call void @llvm.memset.p0.i32(ptr %reg_9, i8 0, i32 400, i1 0)
	br label %Block1
Block1:
	%reg_748 = phi i32 [ %reg_21, %Block2 ], [ 0, %Block0 ]
	%reg_14 = icmp slt i32 %reg_748, 100
	br i1 %reg_14, label %Block2, label %Block3
Block2:
	%reg_16 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 %reg_748
	store i32 0, ptr %reg_16
	%reg_21 = add i32 %reg_748, 1
	br label %Block1
Block3:
	%reg_30 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 1
	%reg_37 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 2
	%reg_44 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 3
	%reg_51 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 4
	%reg_58 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 5
	%reg_65 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 6
	%reg_72 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 7
	%reg_79 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 8
	%reg_86 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 9
	%reg_93 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 10
	%reg_100 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 11
	%reg_107 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 12
	%reg_114 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 13
	%reg_121 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 14
	%reg_128 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 15
	%reg_135 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 16
	%reg_142 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 17
	%reg_149 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 18
	%reg_156 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 19
	%reg_163 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 20
	%reg_170 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 21
	%reg_177 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 22
	%reg_184 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 23
	%reg_191 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 24
	%reg_198 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 25
	%reg_205 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 26
	%reg_212 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 27
	%reg_219 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 28
	%reg_226 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 29
	%reg_233 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 30
	%reg_240 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 31
	%reg_247 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 32
	%reg_254 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 33
	%reg_261 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 34
	%reg_268 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 35
	%reg_275 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 36
	%reg_282 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 37
	%reg_289 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 38
	%reg_296 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 39
	%reg_303 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 40
	%reg_310 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 41
	%reg_317 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 42
	%reg_324 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 43
	%reg_331 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 44
	%reg_338 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 45
	%reg_345 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 46
	%reg_352 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 47
	%reg_359 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 48
	%reg_366 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 49
	%reg_373 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 50
	%reg_380 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 51
	%reg_387 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 52
	%reg_394 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 53
	%reg_401 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 54
	%reg_408 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 55
	%reg_415 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 56
	%reg_422 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 57
	%reg_429 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 58
	%reg_436 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 59
	%reg_443 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 60
	%reg_450 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 61
	%reg_457 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 62
	%reg_464 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 63
	%reg_471 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 64
	%reg_478 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 65
	%reg_485 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 66
	%reg_492 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 67
	%reg_499 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 68
	%reg_506 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 69
	%reg_513 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 70
	%reg_520 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 71
	%reg_527 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 72
	%reg_534 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 73
	%reg_541 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 74
	%reg_548 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 75
	%reg_716 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 99
	%reg_709 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 98
	%reg_702 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 97
	%reg_695 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 96
	%reg_688 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 95
	%reg_681 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 94
	%reg_674 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 93
	%reg_667 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 92
	%reg_660 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 91
	%reg_653 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 90
	%reg_562 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 77
	%reg_555 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 76
	%reg_569 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 78
	%reg_576 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 79
	%reg_583 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 80
	%reg_590 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 81
	%reg_597 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 82
	%reg_604 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 83
	%reg_611 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 84
	%reg_618 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 85
	%reg_625 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 86
	%reg_632 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 87
	%reg_639 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 88
	%reg_646 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 89
	br label %Block4
Block4:
	%reg_746 = phi i32 [ 0, %Block3 ], [ %reg_740, %Block207 ]
	%reg_747 = phi i32 [ 0, %Block3 ], [ %reg_721, %Block207 ]
	%reg_25 = icmp slt i32 %reg_747, %reg_2
	br i1 %reg_25, label %Block5, label %Block6
Block5:
	br label %Block7
Block6:
	call void @putint(i32 %reg_746)
	call void @putch(i32 10)
	ret i32 0
Block7:
	store i32 1, ptr %reg_30
	br label %Block9
Block8:
	%reg_721 = add i32 %reg_747, 1
	br label %Block205
Block9:
	store i32 2, ptr %reg_37
	br label %Block11
Block10:
	br label %Block8
Block11:
	store i32 3, ptr %reg_44
	br label %Block13
Block12:
	br label %Block10
Block13:
	store i32 4, ptr %reg_51
	br label %Block15
Block14:
	br label %Block12
Block15:
	store i32 5, ptr %reg_58
	br label %Block17
Block16:
	br label %Block14
Block17:
	store i32 6, ptr %reg_65
	br label %Block19
Block18:
	br label %Block16
Block19:
	store i32 7, ptr %reg_72
	br label %Block21
Block20:
	br label %Block18
Block21:
	store i32 8, ptr %reg_79
	br label %Block23
Block22:
	br label %Block20
Block23:
	store i32 9, ptr %reg_86
	br label %Block25
Block24:
	br label %Block22
Block25:
	store i32 10, ptr %reg_93
	br label %Block27
Block26:
	br label %Block24
Block27:
	store i32 11, ptr %reg_100
	br label %Block29
Block28:
	br label %Block26
Block29:
	store i32 12, ptr %reg_107
	br label %Block31
Block30:
	br label %Block28
Block31:
	store i32 13, ptr %reg_114
	br label %Block33
Block32:
	br label %Block30
Block33:
	store i32 14, ptr %reg_121
	br label %Block35
Block34:
	br label %Block32
Block35:
	store i32 15, ptr %reg_128
	br label %Block37
Block36:
	br label %Block34
Block37:
	store i32 16, ptr %reg_135
	br label %Block39
Block38:
	br label %Block36
Block39:
	store i32 17, ptr %reg_142
	br label %Block41
Block40:
	br label %Block38
Block41:
	store i32 18, ptr %reg_149
	br label %Block43
Block42:
	br label %Block40
Block43:
	store i32 19, ptr %reg_156
	br label %Block45
Block44:
	br label %Block42
Block45:
	store i32 20, ptr %reg_163
	br label %Block47
Block46:
	br label %Block44
Block47:
	store i32 21, ptr %reg_170
	br label %Block49
Block48:
	br label %Block46
Block49:
	store i32 22, ptr %reg_177
	br label %Block51
Block50:
	br label %Block48
Block51:
	store i32 23, ptr %reg_184
	br label %Block53
Block52:
	br label %Block50
Block53:
	store i32 24, ptr %reg_191
	br label %Block55
Block54:
	br label %Block52
Block55:
	store i32 25, ptr %reg_198
	br label %Block57
Block56:
	br label %Block54
Block57:
	store i32 26, ptr %reg_205
	br label %Block59
Block58:
	br label %Block56
Block59:
	store i32 27, ptr %reg_212
	br label %Block61
Block60:
	br label %Block58
Block61:
	store i32 28, ptr %reg_219
	br label %Block63
Block62:
	br label %Block60
Block63:
	store i32 29, ptr %reg_226
	br label %Block65
Block64:
	br label %Block62
Block65:
	store i32 30, ptr %reg_233
	br label %Block67
Block66:
	br label %Block64
Block67:
	store i32 31, ptr %reg_240
	br label %Block69
Block68:
	br label %Block66
Block69:
	store i32 32, ptr %reg_247
	br label %Block71
Block70:
	br label %Block68
Block71:
	store i32 33, ptr %reg_254
	br label %Block73
Block72:
	br label %Block70
Block73:
	store i32 34, ptr %reg_261
	br label %Block75
Block74:
	br label %Block72
Block75:
	store i32 35, ptr %reg_268
	br label %Block77
Block76:
	br label %Block74
Block77:
	store i32 36, ptr %reg_275
	br label %Block79
Block78:
	br label %Block76
Block79:
	store i32 37, ptr %reg_282
	br label %Block81
Block80:
	br label %Block78
Block81:
	store i32 38, ptr %reg_289
	br label %Block83
Block82:
	br label %Block80
Block83:
	store i32 39, ptr %reg_296
	br label %Block85
Block84:
	br label %Block82
Block85:
	store i32 40, ptr %reg_303
	br label %Block87
Block86:
	br label %Block84
Block87:
	store i32 41, ptr %reg_310
	br label %Block89
Block88:
	br label %Block86
Block89:
	store i32 42, ptr %reg_317
	br label %Block91
Block90:
	br label %Block88
Block91:
	store i32 43, ptr %reg_324
	br label %Block93
Block92:
	br label %Block90
Block93:
	store i32 44, ptr %reg_331
	br label %Block95
Block94:
	br label %Block92
Block95:
	store i32 45, ptr %reg_338
	br label %Block97
Block96:
	br label %Block94
Block97:
	store i32 46, ptr %reg_345
	br label %Block99
Block98:
	br label %Block96
Block99:
	store i32 47, ptr %reg_352
	br label %Block101
Block100:
	br label %Block98
Block101:
	store i32 48, ptr %reg_359
	br label %Block103
Block102:
	br label %Block100
Block103:
	store i32 49, ptr %reg_366
	br label %Block105
Block104:
	br label %Block102
Block105:
	store i32 50, ptr %reg_373
	br label %Block107
Block106:
	br label %Block104
Block107:
	store i32 51, ptr %reg_380
	br label %Block109
Block108:
	br label %Block106
Block109:
	store i32 52, ptr %reg_387
	br label %Block111
Block110:
	br label %Block108
Block111:
	store i32 53, ptr %reg_394
	br label %Block113
Block112:
	br label %Block110
Block113:
	store i32 54, ptr %reg_401
	br label %Block115
Block114:
	br label %Block112
Block115:
	store i32 55, ptr %reg_408
	br label %Block117
Block116:
	br label %Block114
Block117:
	store i32 56, ptr %reg_415
	br label %Block119
Block118:
	br label %Block116
Block119:
	store i32 57, ptr %reg_422
	br label %Block121
Block120:
	br label %Block118
Block121:
	store i32 58, ptr %reg_429
	br label %Block123
Block122:
	br label %Block120
Block123:
	store i32 59, ptr %reg_436
	br label %Block125
Block124:
	br label %Block122
Block125:
	store i32 60, ptr %reg_443
	br label %Block127
Block126:
	br label %Block124
Block127:
	store i32 61, ptr %reg_450
	br label %Block129
Block128:
	br label %Block126
Block129:
	store i32 62, ptr %reg_457
	br label %Block131
Block130:
	br label %Block128
Block131:
	store i32 63, ptr %reg_464
	br label %Block133
Block132:
	br label %Block130
Block133:
	store i32 64, ptr %reg_471
	br label %Block135
Block134:
	br label %Block132
Block135:
	store i32 65, ptr %reg_478
	br label %Block137
Block136:
	br label %Block134
Block137:
	store i32 66, ptr %reg_485
	br label %Block139
Block138:
	br label %Block136
Block139:
	store i32 67, ptr %reg_492
	br label %Block141
Block140:
	br label %Block138
Block141:
	store i32 68, ptr %reg_499
	br label %Block143
Block142:
	br label %Block140
Block143:
	store i32 69, ptr %reg_506
	br label %Block145
Block144:
	br label %Block142
Block145:
	store i32 70, ptr %reg_513
	br label %Block147
Block146:
	br label %Block144
Block147:
	store i32 71, ptr %reg_520
	br label %Block149
Block148:
	br label %Block146
Block149:
	store i32 72, ptr %reg_527
	br label %Block151
Block150:
	br label %Block148
Block151:
	store i32 73, ptr %reg_534
	br label %Block153
Block152:
	br label %Block150
Block153:
	store i32 74, ptr %reg_541
	br label %Block155
Block154:
	br label %Block152
Block155:
	store i32 75, ptr %reg_548
	br label %Block157
Block156:
	br label %Block154
Block157:
	store i32 76, ptr %reg_555
	br label %Block159
Block158:
	br label %Block156
Block159:
	store i32 77, ptr %reg_562
	br label %Block161
Block160:
	br label %Block158
Block161:
	store i32 78, ptr %reg_569
	br label %Block163
Block162:
	br label %Block160
Block163:
	store i32 79, ptr %reg_576
	br label %Block165
Block164:
	br label %Block162
Block165:
	store i32 80, ptr %reg_583
	br label %Block167
Block166:
	br label %Block164
Block167:
	store i32 81, ptr %reg_590
	br label %Block169
Block168:
	br label %Block166
Block169:
	store i32 82, ptr %reg_597
	br label %Block171
Block170:
	br label %Block168
Block171:
	store i32 83, ptr %reg_604
	br label %Block173
Block172:
	br label %Block170
Block173:
	store i32 84, ptr %reg_611
	br label %Block175
Block174:
	br label %Block172
Block175:
	store i32 85, ptr %reg_618
	br label %Block177
Block176:
	br label %Block174
Block177:
	store i32 86, ptr %reg_625
	br label %Block179
Block178:
	br label %Block176
Block179:
	store i32 87, ptr %reg_632
	br label %Block181
Block180:
	br label %Block178
Block181:
	store i32 88, ptr %reg_639
	br label %Block183
Block182:
	br label %Block180
Block183:
	store i32 89, ptr %reg_646
	br label %Block185
Block184:
	br label %Block182
Block185:
	store i32 90, ptr %reg_653
	br label %Block187
Block186:
	br label %Block184
Block187:
	store i32 91, ptr %reg_660
	br label %Block189
Block188:
	br label %Block186
Block189:
	store i32 92, ptr %reg_667
	br label %Block191
Block190:
	br label %Block188
Block191:
	store i32 93, ptr %reg_674
	br label %Block193
Block192:
	br label %Block190
Block193:
	store i32 94, ptr %reg_681
	br label %Block195
Block194:
	br label %Block192
Block195:
	store i32 95, ptr %reg_688
	br label %Block197
Block196:
	br label %Block194
Block197:
	store i32 96, ptr %reg_695
	br label %Block199
Block198:
	br label %Block196
Block199:
	store i32 97, ptr %reg_702
	br label %Block201
Block200:
	br label %Block198
Block201:
	store i32 98, ptr %reg_709
	br label %Block203
Block202:
	br label %Block200
Block203:
	store i32 99, ptr %reg_716
	br label %Block204
Block204:
	br label %Block202
Block205:
	%reg_745 = phi i32 [ %reg_746, %Block8 ], [ %reg_732, %Block206 ]
	%reg_750 = phi i32 [ 0, %Block8 ], [ %reg_736, %Block206 ]
	%reg_727 = icmp slt i32 %reg_750, 100
	br i1 %reg_727, label %Block206, label %Block207
Block206:
	%reg_730 = getelementptr [100 x i32], ptr %reg_9, i32 0, i32 %reg_750
	%reg_731 = load i32, ptr %reg_730
	%reg_732 = add i32 %reg_745, %reg_731
	%reg_736 = add i32 %reg_750, 1
	br label %Block205
Block207:
	%reg_740 = srem i32 %reg_745, 65535
	br label %Block4
}
