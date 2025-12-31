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
	%reg_2 = add i32 1000000, 0
	%reg_4 = add i32 0, 0
	%reg_10 = add i32 10, 0
	%reg_16 = sub i32 %reg_10, %reg_10
	%reg_19 = add i32 %reg_16, %reg_10
	%reg_21 = sub i32 %reg_19, %reg_10
	%reg_27 = add i32 10, 0
	%reg_29 = add i32 0, 0
	%reg_129 = add i32 1, 0
	br label %Block1
Block1:
	%reg_137 = phi i32 [ %reg_130, %Block6 ], [ %reg_4, %Block0 ]
	%reg_142 = phi i32 [ %reg_141, %Block6 ], [ %reg_4, %Block0 ]
	%reg_156 = phi i32 [ %reg_155, %Block6 ], [ %reg_21, %Block0 ]
	%reg_25 = icmp slt i32 %reg_137, %reg_2
	br i1 %reg_25, label %Block2, label %Block3
Block2:
	%reg_28 = srem i32 %reg_137, %reg_27
	%reg_30 = icmp eq i32 %reg_28, %reg_29
	br i1 %reg_30, label %Block4, label %Block5
Block3:
	call void @putint(i32 %reg_142)
	%reg_133 = add i32 10, 0
	call void @putch(i32 %reg_133)
	call void @putint(i32 %reg_156)
	call void @putch(i32 %reg_133)
	%reg_136 = add i32 0, 0
	ret i32 %reg_136
Block4:
	br label %Block6
Block5:
	%reg_34 = add i32 10, 0
	%reg_35 = srem i32 %reg_137, %reg_34
	%reg_36 = add i32 1, 0
	%reg_37 = icmp eq i32 %reg_35, %reg_36
	br i1 %reg_37, label %Block7, label %Block8
Block6:
	%reg_141 = phi i32 [ %reg_142, %Block4 ], [ %reg_140, %Block9 ]
	%reg_155 = phi i32 [ %reg_156, %Block4 ], [ %reg_154, %Block9 ]
	%reg_130 = add i32 %reg_137, %reg_129
	br label %Block1
Block7:
	%reg_39 = add i32 2, 0
	%reg_40 = add i32 %reg_142, %reg_39
	br label %Block9
Block8:
	%reg_43 = add i32 10, 0
	%reg_44 = srem i32 %reg_137, %reg_43
	%reg_45 = add i32 2, 0
	%reg_46 = icmp eq i32 %reg_44, %reg_45
	br i1 %reg_46, label %Block10, label %Block11
Block9:
	%reg_140 = phi i32 [ %reg_40, %Block7 ], [ %reg_139, %Block12 ]
	%reg_154 = phi i32 [ %reg_156, %Block7 ], [ %reg_153, %Block12 ]
	br label %Block6
Block10:
	%reg_48 = add i32 3, 0
	%reg_49 = add i32 %reg_142, %reg_48
	br label %Block12
Block11:
	%reg_52 = add i32 10, 0
	%reg_53 = srem i32 %reg_137, %reg_52
	%reg_54 = add i32 3, 0
	%reg_55 = icmp eq i32 %reg_53, %reg_54
	br i1 %reg_55, label %Block13, label %Block14
Block12:
	%reg_139 = phi i32 [ %reg_49, %Block10 ], [ %reg_138, %Block15 ]
	%reg_153 = phi i32 [ %reg_156, %Block10 ], [ %reg_152, %Block15 ]
	br label %Block9
Block13:
	%reg_57 = add i32 4, 0
	%reg_58 = add i32 %reg_142, %reg_57
	br label %Block15
Block14:
	%reg_61 = add i32 10, 0
	%reg_62 = srem i32 %reg_137, %reg_61
	%reg_63 = add i32 4, 0
	%reg_64 = icmp eq i32 %reg_62, %reg_63
	br i1 %reg_64, label %Block16, label %Block17
Block15:
	%reg_138 = phi i32 [ %reg_58, %Block13 ], [ %reg_143, %Block18 ]
	%reg_152 = phi i32 [ %reg_156, %Block13 ], [ %reg_151, %Block18 ]
	br label %Block12
Block16:
	%reg_66 = add i32 5, 0
	%reg_67 = add i32 %reg_142, %reg_66
	br label %Block18
Block17:
	%reg_70 = add i32 10, 0
	%reg_71 = srem i32 %reg_137, %reg_70
	%reg_72 = add i32 5, 0
	%reg_73 = icmp eq i32 %reg_71, %reg_72
	br i1 %reg_73, label %Block19, label %Block20
Block18:
	%reg_143 = phi i32 [ %reg_67, %Block16 ], [ %reg_144, %Block21 ]
	%reg_151 = phi i32 [ %reg_156, %Block16 ], [ %reg_150, %Block21 ]
	br label %Block15
Block19:
	%reg_75 = add i32 6, 0
	%reg_76 = add i32 %reg_142, %reg_75
	br label %Block21
Block20:
	%reg_79 = add i32 10, 0
	%reg_80 = srem i32 %reg_137, %reg_79
	%reg_81 = add i32 6, 0
	%reg_82 = icmp eq i32 %reg_80, %reg_81
	br i1 %reg_82, label %Block22, label %Block23
Block21:
	%reg_144 = phi i32 [ %reg_76, %Block19 ], [ %reg_145, %Block24 ]
	%reg_150 = phi i32 [ %reg_156, %Block19 ], [ %reg_149, %Block24 ]
	br label %Block18
Block22:
	%reg_84 = add i32 7, 0
	%reg_85 = add i32 %reg_142, %reg_84
	br label %Block24
Block23:
	%reg_90 = add i32 10, 0
	%reg_91 = srem i32 %reg_137, %reg_90
	%reg_92 = add i32 7, 0
	%reg_93 = icmp eq i32 %reg_91, %reg_92
	br i1 %reg_93, label %Block25, label %Block26
Block24:
	%reg_145 = phi i32 [ %reg_85, %Block22 ], [ %reg_146, %Block27 ]
	%reg_149 = phi i32 [ %reg_85, %Block22 ], [ %reg_157, %Block27 ]
	br label %Block21
Block25:
	%reg_95 = add i32 8, 0
	%reg_96 = add i32 %reg_142, %reg_95
	%reg_99 = add i32 3, 0
	%reg_100 = add i32 %reg_156, %reg_99
	br label %Block27
Block26:
	%reg_103 = add i32 10, 0
	%reg_104 = srem i32 %reg_137, %reg_103
	%reg_105 = add i32 8, 0
	%reg_106 = icmp eq i32 %reg_104, %reg_105
	br i1 %reg_106, label %Block28, label %Block29
Block27:
	%reg_146 = phi i32 [ %reg_96, %Block25 ], [ %reg_147, %Block30 ]
	%reg_157 = phi i32 [ %reg_100, %Block25 ], [ %reg_158, %Block30 ]
	br label %Block24
Block28:
	%reg_108 = add i32 9, 0
	%reg_109 = add i32 %reg_142, %reg_108
	%reg_112 = add i32 4, 0
	%reg_113 = add i32 %reg_156, %reg_112
	br label %Block30
Block29:
	%reg_116 = add i32 10, 0
	%reg_117 = srem i32 %reg_137, %reg_116
	%reg_118 = add i32 9, 0
	%reg_119 = icmp eq i32 %reg_117, %reg_118
	br i1 %reg_119, label %Block31, label %Block32
Block30:
	%reg_147 = phi i32 [ %reg_109, %Block28 ], [ %reg_148, %Block32 ]
	%reg_158 = phi i32 [ %reg_113, %Block28 ], [ %reg_159, %Block32 ]
	br label %Block27
Block31:
	%reg_121 = add i32 10, 0
	%reg_122 = add i32 %reg_142, %reg_121
	%reg_125 = add i32 11, 0
	%reg_126 = add i32 %reg_156, %reg_125
	br label %Block32
Block32:
	%reg_148 = phi i32 [ %reg_142, %Block29 ], [ %reg_122, %Block31 ]
	%reg_159 = phi i32 [ %reg_156, %Block29 ], [ %reg_126, %Block31 ]
	br label %Block30
}
