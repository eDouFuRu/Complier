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
define i32 @f(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_4 = alloca i32
	%reg_3 = alloca i32
	store i32 %reg_1, ptr %reg_3
	store i32 %reg_2, ptr %reg_4
	%reg_5 = load i32, ptr %reg_3
	%reg_6 = load i32, ptr %reg_4
	%reg_7 = mul i32 %reg_5, %reg_6
	ret i32 %reg_7
}

define i32 @g(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_4 = alloca i32
	%reg_3 = alloca i32
	store i32 %reg_1, ptr %reg_3
	store i32 %reg_2, ptr %reg_4
	%reg_5 = load i32, ptr %reg_3
	%reg_6 = load i32, ptr %reg_4
	%reg_7 = srem i32 %reg_5, %reg_6
	ret i32 %reg_7
}

define i32 @h(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_4 = alloca i32
	%reg_3 = alloca i32
	store i32 %reg_1, ptr %reg_3
	store i32 %reg_2, ptr %reg_4
	%reg_5 = add i32 2, 0
	%reg_6 = load i32, ptr %reg_3
	%reg_7 = load i32, ptr %reg_4
	%reg_8 = call i32 @g(i32 %reg_6, i32 %reg_7)
	%reg_9 = call i32 @f(i32 %reg_5, i32 %reg_8)
	%reg_10 = load i32, ptr %reg_3
	%reg_11 = load i32, ptr %reg_4
	%reg_12 = call i32 @f(i32 %reg_10, i32 %reg_11)
	%reg_13 = add i32 4, 0
	%reg_14 = call i32 @g(i32 %reg_12, i32 %reg_13)
	%reg_15 = call i32 @f(i32 %reg_9, i32 %reg_14)
	ret i32 %reg_15
}

define i32 @main()
{
Block0:
	%reg_1 = add i32 11, 0
	%reg_2 = add i32 3, 0
	%reg_3 = call i32 @h(i32 %reg_1, i32 %reg_2)
	call void @putint(i32 %reg_3)
	%reg_4 = add i32 0, 0
	ret i32 %reg_4
}
