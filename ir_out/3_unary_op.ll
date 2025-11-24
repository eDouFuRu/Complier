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
	%reg_2 = add i32 10, 0
	store i32 %reg_2, ptr %reg_1
	%reg_3 = load i32, ptr %reg_1
	%reg_4 = icmp eq i32 %reg_3, 0
	%reg_5 = zext i1 %reg_4 to i32
	%reg_6 = icmp eq i32 %reg_5, 0
	%reg_7 = zext i1 %reg_6 to i32
	%reg_8 = icmp eq i32 %reg_7, 0
	%reg_10 = zext i1 %reg_8 to i32
	%reg_9 = sub i32 0, %reg_10
	%reg_11 = icmp ne i32 %reg_10, 0
	br i1 %reg_11, label %Block1, label %Block2
Block1:
	%reg_12 = add i32 1, 0
	%reg_13 = sub i32 0, %reg_12
	%reg_14 = sub i32 0, %reg_13
	%reg_15 = sub i32 0, %reg_14
	store i32 %reg_15, ptr %reg_1
	br label %Block3
Block2:
	%reg_16 = add i32 0, 0
	store i32 %reg_16, ptr %reg_1
	br label %Block3
Block3:
	%reg_17 = load i32, ptr %reg_1
	ret i32 %reg_17
}
