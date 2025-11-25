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
	%reg_1 = alloca i32
	%reg_2 = add i32 0, 0
	store i32 %reg_2, ptr %reg_1
	%reg_3 = alloca i32
	%reg_4 = add i32 0, 0
	store i32 %reg_4, ptr %reg_3
	br label %Block1
Block1:
	%reg_5 = load i32, ptr %reg_3
	%reg_6 = add i32 1, 0
	%reg_7 = icmp slt i32 %reg_5, %reg_6
	br i1 %reg_7, label %Block2, label %Block3
Block2:
	%reg_8 = alloca i32
	%reg_9 = add i32 0, 0
	store i32 %reg_9, ptr %reg_8
	br label %Block4
Block3:
	%reg_144 = load i32, ptr %reg_1
	ret i32 %reg_144
Block4:
	%reg_10 = load i32, ptr %reg_8
	%reg_11 = add i32 1, 0
	%reg_12 = icmp slt i32 %reg_10, %reg_11
	br i1 %reg_12, label %Block5, label %Block6
Block5:
	%reg_13 = alloca i32
	%reg_14 = add i32 0, 0
	store i32 %reg_14, ptr %reg_13
	br label %Block7
Block6:
	%reg_140 = load i32, ptr %reg_3
	%reg_141 = add i32 1, 0
	%reg_142 = add i32 %reg_140, %reg_141
	store i32 %reg_142, ptr %reg_3
	%reg_143 = load i32, ptr %reg_3
	br label %Block1
Block7:
	%reg_15 = load i32, ptr %reg_13
	%reg_16 = add i32 2, 0
	%reg_17 = icmp slt i32 %reg_15, %reg_16
	br i1 %reg_17, label %Block8, label %Block9
Block8:
	%reg_18 = alloca i32
	%reg_19 = add i32 0, 0
	store i32 %reg_19, ptr %reg_18
	br label %Block10
Block9:
	%reg_136 = load i32, ptr %reg_8
	%reg_137 = add i32 1, 0
	%reg_138 = add i32 %reg_136, %reg_137
	store i32 %reg_138, ptr %reg_8
	%reg_139 = load i32, ptr %reg_8
	br label %Block4
Block10:
	%reg_20 = load i32, ptr %reg_18
	%reg_21 = add i32 3, 0
	%reg_22 = icmp slt i32 %reg_20, %reg_21
	br i1 %reg_22, label %Block11, label %Block12
Block11:
	%reg_23 = alloca i32
	%reg_24 = add i32 0, 0
	store i32 %reg_24, ptr %reg_23
	br label %Block13
Block12:
	%reg_132 = load i32, ptr %reg_13
	%reg_133 = add i32 1, 0
	%reg_134 = add i32 %reg_132, %reg_133
	store i32 %reg_134, ptr %reg_13
	%reg_135 = load i32, ptr %reg_13
	br label %Block7
Block13:
	%reg_25 = load i32, ptr %reg_23
	%reg_26 = add i32 5, 0
	%reg_27 = icmp slt i32 %reg_25, %reg_26
	br i1 %reg_27, label %Block14, label %Block15
Block14:
	%reg_28 = alloca i32
	%reg_29 = add i32 0, 0
	store i32 %reg_29, ptr %reg_28
	br label %Block16
Block15:
	%reg_128 = load i32, ptr %reg_18
	%reg_129 = add i32 1, 0
	%reg_130 = add i32 %reg_128, %reg_129
	store i32 %reg_130, ptr %reg_18
	%reg_131 = load i32, ptr %reg_18
	br label %Block10
Block16:
	%reg_30 = load i32, ptr %reg_28
	%reg_31 = add i32 4, 0
	%reg_32 = icmp slt i32 %reg_30, %reg_31
	br i1 %reg_32, label %Block17, label %Block18
Block17:
	%reg_33 = alloca i32
	%reg_34 = add i32 0, 0
	store i32 %reg_34, ptr %reg_33
	br label %Block19
Block18:
	%reg_124 = load i32, ptr %reg_23
	%reg_125 = add i32 1, 0
	%reg_126 = add i32 %reg_124, %reg_125
	store i32 %reg_126, ptr %reg_23
	%reg_127 = load i32, ptr %reg_23
	br label %Block13
Block19:
	%reg_35 = load i32, ptr %reg_33
	%reg_36 = add i32 6, 0
	%reg_37 = icmp slt i32 %reg_35, %reg_36
	br i1 %reg_37, label %Block20, label %Block21
Block20:
	%reg_38 = alloca i32
	%reg_39 = add i32 0, 0
	store i32 %reg_39, ptr %reg_38
	br label %Block22
Block21:
	%reg_120 = load i32, ptr %reg_28
	%reg_121 = add i32 1, 0
	%reg_122 = add i32 %reg_120, %reg_121
	store i32 %reg_122, ptr %reg_28
	%reg_123 = load i32, ptr %reg_28
	br label %Block16
Block22:
	%reg_40 = load i32, ptr %reg_38
	%reg_41 = add i32 5, 0
	%reg_42 = icmp slt i32 %reg_40, %reg_41
	br i1 %reg_42, label %Block23, label %Block24
Block23:
	%reg_43 = alloca i32
	%reg_44 = add i32 0, 0
	store i32 %reg_44, ptr %reg_43
	br label %Block25
Block24:
	%reg_116 = load i32, ptr %reg_33
	%reg_117 = add i32 1, 0
	%reg_118 = add i32 %reg_116, %reg_117
	store i32 %reg_118, ptr %reg_33
	%reg_119 = load i32, ptr %reg_33
	br label %Block19
Block25:
	%reg_45 = load i32, ptr %reg_43
	%reg_46 = add i32 5, 0
	%reg_47 = icmp slt i32 %reg_45, %reg_46
	br i1 %reg_47, label %Block26, label %Block27
Block26:
	%reg_48 = alloca i32
	%reg_49 = add i32 0, 0
	store i32 %reg_49, ptr %reg_48
	br label %Block28
Block27:
	%reg_112 = load i32, ptr %reg_38
	%reg_113 = add i32 1, 0
	%reg_114 = add i32 %reg_112, %reg_113
	store i32 %reg_114, ptr %reg_38
	%reg_115 = load i32, ptr %reg_38
	br label %Block22
Block28:
	%reg_50 = load i32, ptr %reg_48
	%reg_51 = add i32 3, 0
	%reg_52 = icmp slt i32 %reg_50, %reg_51
	br i1 %reg_52, label %Block29, label %Block30
Block29:
	%reg_53 = alloca i32
	%reg_54 = add i32 0, 0
	store i32 %reg_54, ptr %reg_53
	br label %Block31
Block30:
	%reg_108 = load i32, ptr %reg_43
	%reg_109 = add i32 1, 0
	%reg_110 = add i32 %reg_108, %reg_109
	store i32 %reg_110, ptr %reg_43
	%reg_111 = load i32, ptr %reg_43
	br label %Block25
Block31:
	%reg_55 = load i32, ptr %reg_53
	%reg_56 = add i32 2, 0
	%reg_57 = icmp slt i32 %reg_55, %reg_56
	br i1 %reg_57, label %Block32, label %Block33
Block32:
	%reg_58 = alloca i32
	%reg_59 = add i32 0, 0
	store i32 %reg_59, ptr %reg_58
	br label %Block34
Block33:
	%reg_104 = load i32, ptr %reg_48
	%reg_105 = add i32 1, 0
	%reg_106 = add i32 %reg_104, %reg_105
	store i32 %reg_106, ptr %reg_48
	%reg_107 = load i32, ptr %reg_48
	br label %Block28
Block34:
	%reg_60 = load i32, ptr %reg_58
	%reg_61 = add i32 5, 0
	%reg_62 = icmp slt i32 %reg_60, %reg_61
	br i1 %reg_62, label %Block35, label %Block36
Block35:
	%reg_63 = alloca i32
	%reg_64 = add i32 0, 0
	store i32 %reg_64, ptr %reg_63
	br label %Block37
Block36:
	%reg_100 = load i32, ptr %reg_53
	%reg_101 = add i32 2, 0
	%reg_102 = add i32 %reg_100, %reg_101
	store i32 %reg_102, ptr %reg_53
	%reg_103 = load i32, ptr %reg_53
	br label %Block31
Block37:
	%reg_65 = load i32, ptr %reg_63
	%reg_66 = add i32 5, 0
	%reg_67 = icmp slt i32 %reg_65, %reg_66
	br i1 %reg_67, label %Block38, label %Block39
Block38:
	%reg_68 = alloca i32
	%reg_69 = add i32 0, 0
	store i32 %reg_69, ptr %reg_68
	br label %Block40
Block39:
	%reg_96 = load i32, ptr %reg_58
	%reg_97 = add i32 2, 0
	%reg_98 = add i32 %reg_96, %reg_97
	store i32 %reg_98, ptr %reg_58
	%reg_99 = load i32, ptr %reg_58
	br label %Block34
Block40:
	%reg_70 = load i32, ptr %reg_68
	%reg_71 = add i32 3, 0
	%reg_72 = icmp slt i32 %reg_70, %reg_71
	br i1 %reg_72, label %Block41, label %Block42
Block41:
	%reg_73 = alloca i32
	%reg_74 = add i32 0, 0
	store i32 %reg_74, ptr %reg_73
	br label %Block43
Block42:
	%reg_92 = load i32, ptr %reg_63
	%reg_93 = add i32 2, 0
	%reg_94 = add i32 %reg_92, %reg_93
	store i32 %reg_94, ptr %reg_63
	%reg_95 = load i32, ptr %reg_63
	br label %Block37
Block43:
	%reg_75 = load i32, ptr %reg_73
	%reg_76 = add i32 6, 0
	%reg_77 = icmp slt i32 %reg_75, %reg_76
	br i1 %reg_77, label %Block44, label %Block45
Block44:
	%reg_78 = load i32, ptr %reg_1
	%reg_79 = add i32 3, 0
	%reg_80 = add i32 %reg_78, %reg_79
	%reg_81 = add i32 999, 0
	%reg_82 = srem i32 %reg_80, %reg_81
	store i32 %reg_82, ptr %reg_1
	%reg_83 = load i32, ptr %reg_1
	%reg_84 = load i32, ptr %reg_73
	%reg_85 = add i32 3, 0
	%reg_86 = add i32 %reg_84, %reg_85
	store i32 %reg_86, ptr %reg_73
	%reg_87 = load i32, ptr %reg_73
	br label %Block43
Block45:
	%reg_88 = load i32, ptr %reg_68
	%reg_89 = add i32 1, 0
	%reg_90 = add i32 %reg_88, %reg_89
	store i32 %reg_90, ptr %reg_68
	%reg_91 = load i32, ptr %reg_68
	br label %Block40
}
