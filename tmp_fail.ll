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
	%reg_5 = alloca i32
	%reg_6 = add i32 0, 0
	store i32 %reg_6, ptr %reg_5
	%reg_7 = alloca i32
	%reg_8 = add i32 0, 0
	store i32 %reg_8, ptr %reg_7
	%reg_9 = alloca i32
	%reg_10 = add i32 0, 0
	store i32 %reg_10, ptr %reg_9
	%reg_11 = add i32 5, 0
	store i32 %reg_11, ptr %reg_1
	%reg_12 = load i32, ptr %reg_1
	%reg_13 = add i32 5, 0
	store i32 %reg_13, ptr %reg_3
	%reg_14 = load i32, ptr %reg_3
	%reg_15 = add i32 1, 0
	store i32 %reg_15, ptr %reg_5
	%reg_16 = load i32, ptr %reg_5
	%reg_17 = add i32 2, 0
	%reg_18 = sub i32 0, %reg_17
	store i32 %reg_18, ptr %reg_7
	%reg_19 = load i32, ptr %reg_7
	%reg_20 = add i32 2, 0
	store i32 %reg_20, ptr %reg_9
	%reg_21 = load i32, ptr %reg_9
	%reg_22 = load i32, ptr %reg_7
	%reg_23 = add i32 1, 0
	%reg_24 = mul i32 %reg_22, %reg_23
	%reg_25 = add i32 2, 0
	%reg_26 = sdiv i32 %reg_24, %reg_25
	%reg_27 = add i32 0, 0
	%reg_28 = icmp slt i32 %reg_26, %reg_27
	br i1 %reg_28, label %Block4, label %Block3
Block1:
	%reg_43 = load i32, ptr %reg_9
	call void @putint(i32 %reg_43)
	br label %Block2
Block2:
	%reg_44 = load i32, ptr %reg_7
	%reg_45 = add i32 2, 0
	%reg_46 = srem i32 %reg_44, %reg_45
	%reg_47 = add i32 67, 0
	%reg_48 = add i32 %reg_46, %reg_47
	%reg_49 = add i32 0, 0
	%reg_50 = icmp slt i32 %reg_48, %reg_49
	br i1 %reg_50, label %Block10, label %Block9
Block3:
	%reg_29 = load i32, ptr %reg_1
	%reg_30 = load i32, ptr %reg_3
	%reg_31 = sub i32 %reg_29, %reg_30
	%reg_32 = add i32 0, 0
	%reg_33 = icmp ne i32 %reg_31, %reg_32
	br i1 %reg_33, label %Block5, label %Block6
Block4:
	%reg_42 = phi i1 [ %reg_41, %Block3 ], [ %reg_28, %Block0 ]
	br i1 %reg_42, label %Block1, label %Block2
Block5:
	%reg_34 = load i32, ptr %reg_5
	%reg_35 = add i32 3, 0
	%reg_36 = add i32 %reg_34, %reg_35
	%reg_37 = add i32 2, 0
	%reg_38 = srem i32 %reg_36, %reg_37
	%reg_39 = add i32 0, 0
	%reg_40 = icmp ne i32 %reg_38, %reg_39
	br label %Block6
Block6:
	%reg_41 = phi i1 [ 0, %Block3 ], [ %reg_40, %Block5 ]
	br label %Block4
Block7:
	%reg_65 = add i32 4, 0
	store i32 %reg_65, ptr %reg_9
	%reg_66 = load i32, ptr %reg_9
	%reg_67 = load i32, ptr %reg_9
	call void @putint(i32 %reg_67)
	br label %Block8
Block8:
	%reg_68 = add i32 0, 0
	ret i32 %reg_68
Block9:
	%reg_51 = load i32, ptr %reg_1
	%reg_52 = load i32, ptr %reg_3
	%reg_53 = sub i32 %reg_51, %reg_52
	%reg_54 = add i32 0, 0
	%reg_55 = icmp ne i32 %reg_53, %reg_54
	br i1 %reg_55, label %Block11, label %Block12
Block10:
	%reg_64 = phi i1 [ %reg_50, %Block2 ], [ %reg_63, %Block9 ]
	br i1 %reg_64, label %Block7, label %Block8
Block11:
	%reg_56 = load i32, ptr %reg_5
	%reg_57 = add i32 2, 0
	%reg_58 = add i32 %reg_56, %reg_57
	%reg_59 = add i32 2, 0
	%reg_60 = srem i32 %reg_58, %reg_59
	%reg_61 = add i32 0, 0
	%reg_62 = icmp ne i32 %reg_60, %reg_61
	br label %Block12
Block12:
	%reg_63 = phi i1 [ 0, %Block9 ], [ %reg_62, %Block11 ]
	br label %Block10
}
