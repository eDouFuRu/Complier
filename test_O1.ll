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
define i32 @compute(i32 %reg_1)
{
Block0:
	%reg_4 = add i32 2, 0
	%reg_5 = mul i32 %reg_1, %reg_4
	%reg_6 = add i32 1, 0
	%reg_7 = add i32 %reg_5, %reg_6
	ret i32 %reg_7
}

define i32 @main()
{
Block0:
	%reg_2 = add i32 0, 0
	%reg_4 = add i32 0, 0
	br label %Block1
Block1:
	%reg_20 = phi i32 [ %reg_11, %Block2 ], [ %reg_2, %Block0 ]
	%reg_21 = phi i32 [ %reg_15, %Block2 ], [ %reg_4, %Block0 ]
	%reg_6 = add i32 5, 0
	%reg_7 = icmp slt i32 %reg_21, %reg_6
	br i1 %reg_7, label %Block2, label %Block3
Block2:
	%reg_22 = add i32 %reg_21, 0
	br label %Block4
Block3:
	call void @putint(i32 %reg_20)
	%reg_18 = add i32 10, 0
	call void @putch(i32 %reg_18)
	%reg_19 = add i32 0, 0
	ret i32 %reg_19
Block4:
	%reg_23 = add i32 2, 0
	%reg_24 = mul i32 %reg_22, %reg_23
	%reg_25 = add i32 1, 0
	%reg_26 = add i32 %reg_24, %reg_25
	%reg_10 = add i32 %reg_26, 0
	br label %Block5
Block5:
	%reg_11 = add i32 %reg_20, %reg_10
	%reg_14 = add i32 1, 0
	%reg_15 = add i32 %reg_21, %reg_14
	br label %Block1
}
