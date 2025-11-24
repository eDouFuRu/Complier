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
	%reg_2 = alloca i32
	store i32 %reg_1, ptr %reg_2
	%reg_3 = alloca i32
	%reg_4 = add i32 1, 0
	%reg_5 = icmp sle i32 %reg_3, %reg_4
	br i1 %reg_5, label %Block1, label %Block2
Block1:
	%reg_6 = call i32 @getint()
	store i32 %reg_6, ptr %reg_3
	call void @putint(i32 %reg_6)
	br label %Block3
Block2:
	%reg_7 = call i32 @getint()
	store i32 %reg_7, ptr %reg_3
	%reg_8 = add i32 1, 0
	%reg_9 = sub i32 %reg_7, %reg_8
	call void @reverse(i32 %reg_9)
	call void @putint(i32 %reg_9)
	br label %Block3
Block3:
	ret void
}

define i32 @main()
{
Block0:
	%reg_1 = alloca i32
	%reg_2 = add i32 200, 0
	store i32 %reg_2, ptr %reg_1
	call void @reverse(i32 %reg_2)
	%reg_3 = add i32 0, 0
	ret i32 %reg_3
}
