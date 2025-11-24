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
define i32 @ifElseIf()
{
Block0:
	%reg_1 = alloca i32
	%reg_2 = add i32 5, 0
	store i32 %reg_2, ptr %reg_1
	%reg_3 = alloca i32
	%reg_4 = add i32 10, 0
	store i32 %reg_4, ptr %reg_3
	%reg_5 = load i32, ptr %reg_1
	%reg_6 = add i32 6, 0
	%reg_7 = icmp eq i32 %reg_5, %reg_6
	br i1 %reg_7, label %Block5, label %Block4
Block1:
	%reg_12 = load i32, ptr %reg_1
	ret i32 %reg_12
	br label %Block3
Block2:
	%reg_13 = load i32, ptr %reg_3
	%reg_14 = add i32 10, 0
	%reg_15 = icmp eq i32 %reg_13, %reg_14
	br i1 %reg_15, label %Block9, label %Block10
Block3:
	%reg_34 = load i32, ptr %reg_1
	ret i32 %reg_34
Block4:
	%reg_8 = load i32, ptr %reg_3
	%reg_9 = add i32 11, 0
	%reg_10 = icmp eq i32 %reg_8, %reg_9
	br label %Block5
Block5:
	%reg_11 = phi i1 [ %reg_10, %Block4 ], [ 1, %Block0 ]
	br i1 %reg_11, label %Block1, label %Block2
Block6:
	%reg_20 = add i32 25, 0
	store i32 %reg_20, ptr %reg_1
	br label %Block8
Block7:
	%reg_21 = load i32, ptr %reg_3
	%reg_22 = add i32 10, 0
	%reg_23 = icmp eq i32 %reg_21, %reg_22
	br i1 %reg_23, label %Block14, label %Block15
Block8:
	br label %Block3
Block9:
	%reg_16 = load i32, ptr %reg_1
	%reg_17 = add i32 1, 0
	%reg_18 = icmp eq i32 %reg_16, %reg_17
	br label %Block10
Block10:
	%reg_19 = phi i1 [ 0, %Block2 ], [ %reg_18, %Block9 ]
	br i1 %reg_19, label %Block6, label %Block7
Block11:
	%reg_29 = load i32, ptr %reg_1
	%reg_30 = add i32 15, 0
	%reg_31 = add i32 %reg_29, %reg_30
	store i32 %reg_31, ptr %reg_1
	br label %Block13
Block12:
	%reg_32 = load i32, ptr %reg_1
	%reg_33 = sub i32 0, %reg_32
	store i32 %reg_33, ptr %reg_1
	br label %Block13
Block13:
	br label %Block8
Block14:
	%reg_24 = load i32, ptr %reg_1
	%reg_25 = add i32 5, 0
	%reg_26 = sub i32 0, %reg_25
	%reg_27 = icmp eq i32 %reg_24, %reg_26
	br label %Block15
Block15:
	%reg_28 = phi i1 [ 0, %Block7 ], [ %reg_27, %Block14 ]
	br i1 %reg_28, label %Block11, label %Block12
}

define i32 @main()
{
Block0:
	%reg_1 = call i32 @ifElseIf()
	call void @putint(i32 %reg_1)
	%reg_2 = add i32 0, 0
	ret i32 %reg_2
}
