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
define void @move(i32 %reg_1, i32 %reg_2)
{
Block0:
	call void @putint(i32 %reg_1)
	%reg_6 = add i32 32, 0
	call void @putch(i32 %reg_6)
	call void @putint(i32 %reg_2)
	%reg_8 = add i32 44, 0
	call void @putch(i32 %reg_8)
	%reg_9 = add i32 32, 0
	call void @putch(i32 %reg_9)
	ret void
}

define void @hanoi(i32 %reg_1, i32 %reg_2, i32 %reg_3, i32 %reg_4)
{
Block0:
	%reg_10 = add i32 1, 0
	%reg_11 = icmp eq i32 %reg_1, %reg_10
	br i1 %reg_11, label %Block1, label %Block2
Block1:
	call void @putint(i32 %reg_2)
	%reg_28 = add i32 32, 0
	call void @putch(i32 %reg_28)
	call void @putint(i32 %reg_4)
	%reg_29 = add i32 44, 0
	call void @putch(i32 %reg_29)
	%reg_30 = add i32 32, 0
	call void @putch(i32 %reg_30)
	br label %Block3
Block2:
	%reg_15 = add i32 1, 0
	%reg_16 = sub i32 %reg_1, %reg_15
	call void @hanoi(i32 %reg_16, i32 %reg_2, i32 %reg_4, i32 %reg_3)
	call void @putint(i32 %reg_2)
	%reg_31 = add i32 32, 0
	call void @putch(i32 %reg_31)
	call void @putint(i32 %reg_4)
	%reg_32 = add i32 44, 0
	call void @putch(i32 %reg_32)
	%reg_33 = add i32 32, 0
	call void @putch(i32 %reg_33)
	%reg_23 = add i32 1, 0
	%reg_24 = sub i32 %reg_1, %reg_23
	call void @hanoi(i32 %reg_24, i32 %reg_3, i32 %reg_2, i32 %reg_4)
	br label %Block3
Block3:
	ret void
}

define i32 @main()
{
Block0:
	%reg_2 = call i32 @getint()
	br label %Block1
Block1:
	%reg_16 = phi i32 [ %reg_2, %Block0 ], [ %reg_13, %Block4 ]
	%reg_4 = add i32 0, 0
	%reg_5 = icmp sgt i32 %reg_16, %reg_4
	br i1 %reg_5, label %Block2, label %Block3
Block2:
	%reg_6 = call i32 @getint()
	%reg_7 = add i32 1, 0
	%reg_8 = add i32 2, 0
	%reg_9 = add i32 3, 0
	br label %Block5
Block3:
	%reg_15 = add i32 0, 0
	ret i32 %reg_15
Block4:
	%reg_10 = add i32 10, 0
	call void @putch(i32 %reg_10)
	%reg_12 = add i32 1, 0
	%reg_13 = sub i32 %reg_16, %reg_12
	br label %Block1
Block5:
	%reg_17 = add i32 1, 0
	%reg_18 = icmp eq i32 %reg_6, %reg_17
	br i1 %reg_18, label %Block6, label %Block7
Block6:
	call void @putint(i32 %reg_7)
	%reg_19 = add i32 32, 0
	call void @putch(i32 %reg_19)
	call void @putint(i32 %reg_9)
	%reg_20 = add i32 44, 0
	call void @putch(i32 %reg_20)
	%reg_21 = add i32 32, 0
	call void @putch(i32 %reg_21)
	br label %Block8
Block7:
	%reg_23 = sub i32 %reg_6, %reg_22
	br label %Block15
Block8:
	br label %Block4
Block9:
	call void @putint(i32 %reg_7)
	%reg_24 = add i32 32, 0
	call void @putch(i32 %reg_24)
	call void @putint(i32 %reg_9)
	%reg_25 = add i32 44, 0
	call void @putch(i32 %reg_25)
	%reg_26 = add i32 32, 0
	call void @putch(i32 %reg_26)
	%reg_27 = add i32 1, 0
	%reg_28 = sub i32 %reg_6, %reg_27
	br label %Block20
Block10:
	%reg_29 = add i32 1, 0
	%reg_30 = icmp eq i32 %reg_23, %reg_29
	br i1 %reg_30, label %Block11, label %Block12
Block11:
	call void @putint(i32 %reg_7)
	%reg_31 = add i32 32, 0
	call void @putch(i32 %reg_31)
	call void @putint(i32 %reg_8)
	%reg_32 = add i32 44, 0
	call void @putch(i32 %reg_32)
	%reg_33 = add i32 32, 0
	call void @putch(i32 %reg_33)
	br label %Block13
Block12:
	%reg_35 = sub i32 %reg_23, %reg_34
	call void @hanoi(i32 %reg_35, i32 %reg_7, i32 %reg_8, i32 %reg_9)
	br label %Block25
Block13:
	br label %Block9
Block14:
	br label %Block10
Block15:
	%reg_41 = add i32 1, 0
	%reg_42 = icmp eq i32 %reg_23, %reg_41
	br i1 %reg_42, label %Block16, label %Block17
Block16:
	call void @putint(i32 %reg_7)
	%reg_43 = add i32 32, 0
	call void @putch(i32 %reg_43)
	call void @putint(i32 %reg_8)
	%reg_44 = add i32 44, 0
	call void @putch(i32 %reg_44)
	%reg_45 = add i32 32, 0
	call void @putch(i32 %reg_45)
	br label %Block18
Block17:
	%reg_46 = add i32 1, 0
	%reg_47 = sub i32 %reg_23, %reg_46
	call void @hanoi(i32 %reg_47, i32 %reg_7, i32 %reg_8, i32 %reg_9)
	call void @putint(i32 %reg_7)
	%reg_48 = add i32 32, 0
	call void @putch(i32 %reg_48)
	call void @putint(i32 %reg_8)
	%reg_49 = add i32 44, 0
	call void @putch(i32 %reg_49)
	%reg_50 = add i32 32, 0
	call void @putch(i32 %reg_50)
	%reg_51 = add i32 1, 0
	%reg_52 = sub i32 %reg_23, %reg_51
	call void @hanoi(i32 %reg_52, i32 %reg_9, i32 %reg_7, i32 %reg_8)
	br label %Block18
Block18:
	br label %Block14
Block19:
	br label %Block8
Block20:
	%reg_53 = add i32 1, 0
	%reg_54 = icmp eq i32 %reg_28, %reg_53
	br i1 %reg_54, label %Block21, label %Block22
Block21:
	call void @putint(i32 %reg_8)
	%reg_55 = add i32 32, 0
	call void @putch(i32 %reg_55)
	call void @putint(i32 %reg_9)
	%reg_56 = add i32 44, 0
	call void @putch(i32 %reg_56)
	%reg_57 = add i32 32, 0
	call void @putch(i32 %reg_57)
	br label %Block23
Block22:
	%reg_58 = add i32 1, 0
	%reg_59 = sub i32 %reg_28, %reg_58
	call void @hanoi(i32 %reg_59, i32 %reg_8, i32 %reg_9, i32 %reg_7)
	call void @putint(i32 %reg_8)
	%reg_60 = add i32 32, 0
	call void @putch(i32 %reg_60)
	call void @putint(i32 %reg_9)
	%reg_61 = add i32 44, 0
	call void @putch(i32 %reg_61)
	%reg_62 = add i32 32, 0
	call void @putch(i32 %reg_62)
	%reg_63 = add i32 1, 0
	%reg_64 = sub i32 %reg_28, %reg_63
	call void @hanoi(i32 %reg_64, i32 %reg_7, i32 %reg_8, i32 %reg_9)
	br label %Block23
Block23:
	br label %Block19
Block24:
	call void @putint(i32 %reg_7)
	%reg_36 = add i32 32, 0
	call void @putch(i32 %reg_36)
	call void @putint(i32 %reg_8)
	%reg_37 = add i32 44, 0
	call void @putch(i32 %reg_37)
	%reg_38 = add i32 32, 0
	call void @putch(i32 %reg_38)
	%reg_39 = add i32 1, 0
	%reg_40 = sub i32 %reg_23, %reg_39
	call void @hanoi(i32 %reg_40, i32 %reg_9, i32 %reg_7, i32 %reg_8)
	br label %Block13
Block25:
	%reg_65 = add i32 1, 0
	%reg_66 = icmp eq i32 %reg_35, %reg_65
	br i1 %reg_66, label %Block26, label %Block27
Block26:
	call void @putint(i32 %reg_7)
	%reg_67 = add i32 32, 0
	call void @putch(i32 %reg_67)
	call void @putint(i32 %reg_9)
	%reg_68 = add i32 44, 0
	call void @putch(i32 %reg_68)
	%reg_69 = add i32 32, 0
	call void @putch(i32 %reg_69)
	br label %Block28
Block27:
	%reg_70 = add i32 1, 0
	%reg_71 = sub i32 %reg_35, %reg_70
	call void @hanoi(i32 %reg_71, i32 %reg_7, i32 %reg_9, i32 %reg_8)
	call void @putint(i32 %reg_7)
	%reg_72 = add i32 32, 0
	call void @putch(i32 %reg_72)
	call void @putint(i32 %reg_9)
	%reg_73 = add i32 44, 0
	call void @putch(i32 %reg_73)
	%reg_74 = add i32 32, 0
	call void @putch(i32 %reg_74)
	%reg_75 = add i32 1, 0
	%reg_76 = sub i32 %reg_35, %reg_75
	call void @hanoi(i32 %reg_76, i32 %reg_8, i32 %reg_7, i32 %reg_9)
	br label %Block28
Block28:
	br label %Block24
}
