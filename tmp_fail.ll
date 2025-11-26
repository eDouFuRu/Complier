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
define i32 @func(i32 %reg_1)
{
Block0:
	%reg_2 = alloca i32
	store i32 %reg_1, ptr %reg_2
	%reg_3 = load i32, ptr %reg_2
	%reg_4 = add i32 50, 0
	%reg_5 = icmp sle i32 %reg_3, %reg_4
	br i1 %reg_5, label %Block1, label %Block2
Block1:
	%reg_6 = load i32, ptr %reg_2
	call void @putint(i32 %reg_6)
	%reg_7 = add i32 1, 0
	ret i32 %reg_7
Block2:
	%reg_8 = load i32, ptr %reg_2
	call void @putint(i32 %reg_8)
	%reg_9 = add i32 0, 0
	ret i32 %reg_9
Block3:
	ret i32 0
}

define i32 @main()
{
Block0:
	%reg_1 = alloca i32
	%reg_2 = add i32 0, 0
	store i32 %reg_2, ptr %reg_1
	%reg_3 = add i32 0, 0
	%reg_4 = call i32 @func(i32 %reg_3)
	%reg_5 = add i32 1, 0
	%reg_6 = icmp eq i32 %reg_4, %reg_5
	br i1 %reg_6, label %Block5, label %Block4
Block1:
	%reg_17 = add i32 0, 0
	store i32 %reg_17, ptr %reg_1
	%reg_18 = load i32, ptr %reg_1
	br label %Block3
Block2:
	%reg_19 = add i32 1, 0
	store i32 %reg_19, ptr %reg_1
	%reg_20 = load i32, ptr %reg_1
	br label %Block3
Block3:
	%reg_21 = add i32 50, 0
	%reg_22 = call i32 @func(i32 %reg_21)
	%reg_23 = add i32 1, 0
	%reg_24 = icmp eq i32 %reg_22, %reg_23
	br i1 %reg_24, label %Block11, label %Block12
Block4:
	%reg_7 = add i32 50, 0
	%reg_8 = call i32 @func(i32 %reg_7)
	%reg_9 = add i32 1, 0
	%reg_10 = icmp eq i32 %reg_8, %reg_9
	br i1 %reg_10, label %Block6, label %Block7
Block5:
	%reg_16 = phi i1 [ %reg_15, %Block7 ], [ %reg_6, %Block0 ]
	br i1 %reg_16, label %Block1, label %Block2
Block6:
	%reg_11 = add i32 100, 0
	%reg_12 = call i32 @func(i32 %reg_11)
	%reg_13 = add i32 0, 0
	%reg_14 = icmp eq i32 %reg_12, %reg_13
	br label %Block7
Block7:
	%reg_15 = phi i1 [ 0, %Block4 ], [ %reg_14, %Block6 ]
	br label %Block5
Block8:
	%reg_35 = add i32 0, 0
	store i32 %reg_35, ptr %reg_1
	%reg_36 = load i32, ptr %reg_1
	br label %Block10
Block9:
	%reg_37 = add i32 1, 0
	store i32 %reg_37, ptr %reg_1
	%reg_38 = load i32, ptr %reg_1
	br label %Block10
Block10:
	%reg_39 = add i32 0, 0
	ret i32 %reg_39
Block11:
	%reg_25 = add i32 40, 0
	%reg_26 = call i32 @func(i32 %reg_25)
	%reg_27 = add i32 1, 0
	%reg_28 = icmp eq i32 %reg_26, %reg_27
	br label %Block12
Block12:
	%reg_29 = phi i1 [ 0, %Block3 ], [ %reg_28, %Block11 ]
	br i1 %reg_29, label %Block14, label %Block13
Block13:
	%reg_30 = add i32 1, 0
	%reg_31 = call i32 @func(i32 %reg_30)
	%reg_32 = add i32 1, 0
	%reg_33 = icmp eq i32 %reg_31, %reg_32
	br label %Block14
Block14:
	%reg_34 = phi i1 [ %reg_29, %Block3 ], [ %reg_33, %Block13 ]
	br i1 %reg_34, label %Block8, label %Block9
}
