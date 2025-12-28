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
define void @reverse(i32 %reg_1)
{
Block0:
	%reg_6 = add i32 1, 0
	%reg_7 = icmp sle i32 %reg_1, %reg_6
	br i1 %reg_7, label %Block1, label %Block2
Block1:
	%reg_8 = call i32 @getint()
	call void @putint(i32 %reg_8)
	br label %Block3
Block2:
	%reg_11 = call i32 @getint()
	%reg_14 = add i32 1, 0
	%reg_15 = sub i32 %reg_1, %reg_14
	call void @reverse(i32 %reg_15)
	call void @putint(i32 %reg_11)
	br label %Block3
Block3:
	ret void
}

define i32 @main()
{
Block0:
	%reg_2 = add i32 200, 0
	br label %Block2
Block1:
	%reg_4 = add i32 0, 0
	ret i32 %reg_4
Block2:
	%reg_6 = add i32 1, 0
	%reg_7 = icmp sle i32 %reg_2, %reg_6
	br i1 %reg_7, label %Block3, label %Block4
Block3:
	%reg_8 = call i32 @getint()
	call void @putint(i32 %reg_8)
	br label %Block5
Block4:
	%reg_9 = call i32 @getint()
	%reg_10 = add i32 1, 0
	%reg_11 = sub i32 %reg_2, %reg_10
	br label %Block7
Block5:
	br label %Block1
Block6:
	call void @putint(i32 %reg_9)
	br label %Block5
Block7:
	%reg_14 = add i32 1, 0
	%reg_15 = icmp sle i32 %reg_11, %reg_14
	br i1 %reg_15, label %Block8, label %Block9
Block8:
	%reg_16 = call i32 @getint()
	call void @putint(i32 %reg_16)
	br label %Block10
Block9:
	%reg_17 = call i32 @getint()
	%reg_18 = add i32 1, 0
	%reg_19 = sub i32 %reg_11, %reg_18
	br label %Block12
Block10:
	br label %Block6
Block11:
	call void @putint(i32 %reg_17)
	br label %Block10
Block12:
	%reg_22 = add i32 1, 0
	%reg_23 = icmp sle i32 %reg_19, %reg_22
	br i1 %reg_23, label %Block13, label %Block14
Block13:
	%reg_24 = call i32 @getint()
	call void @putint(i32 %reg_24)
	br label %Block15
Block14:
	%reg_25 = call i32 @getint()
	%reg_26 = add i32 1, 0
	%reg_27 = sub i32 %reg_19, %reg_26
	call void @reverse(i32 %reg_27)
	call void @putint(i32 %reg_25)
	br label %Block15
Block15:
	br label %Block11
}
