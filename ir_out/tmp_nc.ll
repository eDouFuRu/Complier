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
	%reg_7 = mul i32 %reg_1, %reg_2
	ret i32 %reg_7
}

define i32 @g(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_7 = srem i32 %reg_1, %reg_2
	ret i32 %reg_7
}

define i32 @h(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_5 = add i32 2, 0
	%reg_16 = srem i32 %reg_1, %reg_2
	%reg_17 = mul i32 %reg_5, %reg_16
	%reg_18 = mul i32 %reg_1, %reg_2
	%reg_13 = add i32 4, 0
	%reg_19 = srem i32 %reg_18, %reg_13
	%reg_20 = mul i32 %reg_17, %reg_19
	ret i32 %reg_20
}

define i32 @main()
{
Block0:
	%reg_1 = add i32 11, 0
	%reg_2 = add i32 3, 0
	%reg_5 = add i32 2, 0
	%reg_6 = srem i32 %reg_1, %reg_2
	%reg_7 = mul i32 %reg_5, %reg_6
	%reg_8 = mul i32 %reg_1, %reg_2
	%reg_9 = add i32 4, 0
	%reg_10 = srem i32 %reg_8, %reg_9
	%reg_11 = mul i32 %reg_7, %reg_10
	call void @putint(i32 %reg_11)
	%reg_4 = add i32 0, 0
	ret i32 %reg_4
}
