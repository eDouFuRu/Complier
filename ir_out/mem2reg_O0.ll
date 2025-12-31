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
	%reg_13 = alloca i32
	%reg_11 = alloca i32
	%reg_9 = alloca i32
	%reg_7 = alloca i32
	%reg_5 = alloca i32
	%reg_3 = alloca i32
	%reg_1 = alloca i32
	%reg_2 = add i32 1000000, 0
	store i32 %reg_2, ptr %reg_1
	%reg_4 = add i32 0, 0
	store i32 %reg_4, ptr %reg_3
	%reg_6 = add i32 0, 0
	store i32 %reg_6, ptr %reg_5
	%reg_8 = add i32 0, 0
	store i32 %reg_8, ptr %reg_7
	%reg_10 = add i32 10, 0
	store i32 %reg_10, ptr %reg_9
	%reg_12 = add i32 10, 0
	store i32 %reg_12, ptr %reg_11
	%reg_14 = load i32, ptr %reg_9
	%reg_15 = load i32, ptr %reg_11
	%reg_16 = sub i32 %reg_14, %reg_15
	store i32 %reg_16, ptr %reg_13
	%reg_17 = load i32, ptr %reg_13
	%reg_18 = load i32, ptr %reg_9
	%reg_19 = add i32 %reg_17, %reg_18
	%reg_20 = load i32, ptr %reg_11
	%reg_21 = sub i32 %reg_19, %reg_20
	store i32 %reg_21, ptr %reg_7
	%reg_22 = load i32, ptr %reg_7
	br label %Block1
Block1:
	%reg_23 = load i32, ptr %reg_3
	%reg_24 = load i32, ptr %reg_1
	%reg_25 = icmp slt i32 %reg_23, %reg_24
	br i1 %reg_25, label %Block2, label %Block3
Block2:
	%reg_26 = load i32, ptr %reg_3
	%reg_27 = add i32 10, 0
	%reg_28 = srem i32 %reg_26, %reg_27
	%reg_29 = add i32 0, 0
	%reg_30 = icmp eq i32 %reg_28, %reg_29
	br i1 %reg_30, label %Block4, label %Block5
Block3:
	%reg_132 = load i32, ptr %reg_5
	call void @putint(i32 %reg_132)
	%reg_133 = add i32 10, 0
	call void @putch(i32 %reg_133)
	%reg_134 = load i32, ptr %reg_7
	call void @putint(i32 %reg_134)
	%reg_135 = add i32 10, 0
	call void @putch(i32 %reg_135)
	%reg_136 = add i32 0, 0
	ret i32 %reg_136
Block4:
	%reg_31 = load i32, ptr %reg_5
	store i32 %reg_31, ptr %reg_5
	%reg_32 = load i32, ptr %reg_5
	br label %Block6
Block5:
	%reg_33 = load i32, ptr %reg_3
	%reg_34 = add i32 10, 0
	%reg_35 = srem i32 %reg_33, %reg_34
	%reg_36 = add i32 1, 0
	%reg_37 = icmp eq i32 %reg_35, %reg_36
	br i1 %reg_37, label %Block7, label %Block8
Block6:
	%reg_128 = load i32, ptr %reg_3
	%reg_129 = add i32 1, 0
	%reg_130 = add i32 %reg_128, %reg_129
	store i32 %reg_130, ptr %reg_3
	%reg_131 = load i32, ptr %reg_3
	br label %Block1
Block7:
	%reg_38 = load i32, ptr %reg_5
	%reg_39 = add i32 2, 0
	%reg_40 = add i32 %reg_38, %reg_39
	store i32 %reg_40, ptr %reg_5
	%reg_41 = load i32, ptr %reg_5
	br label %Block9
Block8:
	%reg_42 = load i32, ptr %reg_3
	%reg_43 = add i32 10, 0
	%reg_44 = srem i32 %reg_42, %reg_43
	%reg_45 = add i32 2, 0
	%reg_46 = icmp eq i32 %reg_44, %reg_45
	br i1 %reg_46, label %Block10, label %Block11
Block9:
	br label %Block6
Block10:
	%reg_47 = load i32, ptr %reg_5
	%reg_48 = add i32 3, 0
	%reg_49 = add i32 %reg_47, %reg_48
	store i32 %reg_49, ptr %reg_5
	%reg_50 = load i32, ptr %reg_5
	br label %Block12
Block11:
	%reg_51 = load i32, ptr %reg_3
	%reg_52 = add i32 10, 0
	%reg_53 = srem i32 %reg_51, %reg_52
	%reg_54 = add i32 3, 0
	%reg_55 = icmp eq i32 %reg_53, %reg_54
	br i1 %reg_55, label %Block13, label %Block14
Block12:
	br label %Block9
Block13:
	%reg_56 = load i32, ptr %reg_5
	%reg_57 = add i32 4, 0
	%reg_58 = add i32 %reg_56, %reg_57
	store i32 %reg_58, ptr %reg_5
	%reg_59 = load i32, ptr %reg_5
	br label %Block15
Block14:
	%reg_60 = load i32, ptr %reg_3
	%reg_61 = add i32 10, 0
	%reg_62 = srem i32 %reg_60, %reg_61
	%reg_63 = add i32 4, 0
	%reg_64 = icmp eq i32 %reg_62, %reg_63
	br i1 %reg_64, label %Block16, label %Block17
Block15:
	br label %Block12
Block16:
	%reg_65 = load i32, ptr %reg_5
	%reg_66 = add i32 5, 0
	%reg_67 = add i32 %reg_65, %reg_66
	store i32 %reg_67, ptr %reg_5
	%reg_68 = load i32, ptr %reg_5
	br label %Block18
Block17:
	%reg_69 = load i32, ptr %reg_3
	%reg_70 = add i32 10, 0
	%reg_71 = srem i32 %reg_69, %reg_70
	%reg_72 = add i32 5, 0
	%reg_73 = icmp eq i32 %reg_71, %reg_72
	br i1 %reg_73, label %Block19, label %Block20
Block18:
	br label %Block15
Block19:
	%reg_74 = load i32, ptr %reg_5
	%reg_75 = add i32 6, 0
	%reg_76 = add i32 %reg_74, %reg_75
	store i32 %reg_76, ptr %reg_5
	%reg_77 = load i32, ptr %reg_5
	br label %Block21
Block20:
	%reg_78 = load i32, ptr %reg_3
	%reg_79 = add i32 10, 0
	%reg_80 = srem i32 %reg_78, %reg_79
	%reg_81 = add i32 6, 0
	%reg_82 = icmp eq i32 %reg_80, %reg_81
	br i1 %reg_82, label %Block22, label %Block23
Block21:
	br label %Block18
Block22:
	%reg_83 = load i32, ptr %reg_5
	%reg_84 = add i32 7, 0
	%reg_85 = add i32 %reg_83, %reg_84
	store i32 %reg_85, ptr %reg_5
	%reg_86 = load i32, ptr %reg_5
	%reg_87 = load i32, ptr %reg_5
	store i32 %reg_87, ptr %reg_7
	%reg_88 = load i32, ptr %reg_7
	br label %Block24
Block23:
	%reg_89 = load i32, ptr %reg_3
	%reg_90 = add i32 10, 0
	%reg_91 = srem i32 %reg_89, %reg_90
	%reg_92 = add i32 7, 0
	%reg_93 = icmp eq i32 %reg_91, %reg_92
	br i1 %reg_93, label %Block25, label %Block26
Block24:
	br label %Block21
Block25:
	%reg_94 = load i32, ptr %reg_5
	%reg_95 = add i32 8, 0
	%reg_96 = add i32 %reg_94, %reg_95
	store i32 %reg_96, ptr %reg_5
	%reg_97 = load i32, ptr %reg_5
	%reg_98 = load i32, ptr %reg_7
	%reg_99 = add i32 3, 0
	%reg_100 = add i32 %reg_98, %reg_99
	store i32 %reg_100, ptr %reg_7
	%reg_101 = load i32, ptr %reg_7
	br label %Block27
Block26:
	%reg_102 = load i32, ptr %reg_3
	%reg_103 = add i32 10, 0
	%reg_104 = srem i32 %reg_102, %reg_103
	%reg_105 = add i32 8, 0
	%reg_106 = icmp eq i32 %reg_104, %reg_105
	br i1 %reg_106, label %Block28, label %Block29
Block27:
	br label %Block24
Block28:
	%reg_107 = load i32, ptr %reg_5
	%reg_108 = add i32 9, 0
	%reg_109 = add i32 %reg_107, %reg_108
	store i32 %reg_109, ptr %reg_5
	%reg_110 = load i32, ptr %reg_5
	%reg_111 = load i32, ptr %reg_7
	%reg_112 = add i32 4, 0
	%reg_113 = add i32 %reg_111, %reg_112
	store i32 %reg_113, ptr %reg_7
	%reg_114 = load i32, ptr %reg_7
	br label %Block30
Block29:
	%reg_115 = load i32, ptr %reg_3
	%reg_116 = add i32 10, 0
	%reg_117 = srem i32 %reg_115, %reg_116
	%reg_118 = add i32 9, 0
	%reg_119 = icmp eq i32 %reg_117, %reg_118
	br i1 %reg_119, label %Block31, label %Block32
Block30:
	br label %Block27
Block31:
	%reg_120 = load i32, ptr %reg_5
	%reg_121 = add i32 10, 0
	%reg_122 = add i32 %reg_120, %reg_121
	store i32 %reg_122, ptr %reg_5
	%reg_123 = load i32, ptr %reg_5
	%reg_124 = load i32, ptr %reg_7
	%reg_125 = add i32 11, 0
	%reg_126 = add i32 %reg_124, %reg_125
	store i32 %reg_126, ptr %reg_7
	%reg_127 = load i32, ptr %reg_7
	br label %Block32
Block32:
	br label %Block30
}
