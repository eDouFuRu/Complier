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
@a = global [4096 x i32] zeroinitializer

; Function Definitions
define i32 @f1(ptr %reg_1)
{
Block0:
	%reg_2 = alloca ptr
	store ptr %reg_1, ptr %reg_2
	%reg_3 = add i32 5, 0
	%reg_4 = getelementptr [4096 x i32], ptr @a, i32 0, i32 %reg_3
	%reg_5 = add i32 4000, 0
	store i32 %reg_5, ptr %reg_4
	%reg_6 = load i32, ptr %reg_4
	%reg_7 = add i32 4000, 0
	%reg_8 = getelementptr [4096 x i32], ptr @a, i32 0, i32 %reg_7
	%reg_9 = add i32 3, 0
	store i32 %reg_9, ptr %reg_8
	%reg_10 = load i32, ptr %reg_8
	%reg_11 = add i32 4095, 0
	%reg_12 = getelementptr [4096 x i32], ptr @a, i32 0, i32 %reg_11
	%reg_13 = add i32 7, 0
	store i32 %reg_13, ptr %reg_12
	%reg_14 = load i32, ptr %reg_12
	%reg_15 = add i32 4095, 0
	%reg_16 = getelementptr [4096 x i32], ptr @a, i32 0, i32 %reg_15
	%reg_17 = load i32, ptr %reg_16
	%reg_18 = getelementptr i32, ptr %reg_2, i32 %reg_17
	%reg_19 = add i32 2216, 0
	%reg_20 = getelementptr [4096 x i32], ptr @a, i32 0, i32 %reg_19
	%reg_21 = load i32, ptr %reg_20
	%reg_22 = add i32 9, 0
	%reg_23 = add i32 %reg_21, %reg_22
	store i32 %reg_23, ptr %reg_18
	%reg_24 = load i32, ptr %reg_18
	%reg_25 = add i32 5, 0
	%reg_26 = getelementptr [4096 x i32], ptr @a, i32 0, i32 %reg_25
	%reg_27 = load i32, ptr %reg_26
	%reg_28 = getelementptr [4096 x i32], ptr @a, i32 0, i32 %reg_27
	%reg_29 = load i32, ptr %reg_28
	ret i32 %reg_29
}

define i32 @main()
{
Block0:
	%reg_14 = alloca [1024 x [4 x i32]]
	%reg_1 = alloca [4 x [1024 x i32]]
	call void @llvm.memset.p0.i32(ptr %reg_1, i8 0, i32 16384, i1 0)
	%reg_2 = add i32 1, 0
	%reg_3 = getelementptr [4 x [1024 x i32]], ptr %reg_1, i32 0, i32 0, i32 0
	store i32 %reg_2, ptr %reg_3
	%reg_4 = add i32 2, 0
	%reg_5 = getelementptr [4 x [1024 x i32]], ptr %reg_1, i32 0, i32 0, i32 1
	store i32 %reg_4, ptr %reg_5
	%reg_6 = add i32 3, 0
	%reg_7 = getelementptr [4 x [1024 x i32]], ptr %reg_1, i32 0, i32 0, i32 2
	store i32 %reg_6, ptr %reg_7
	%reg_8 = add i32 4, 0
	%reg_9 = getelementptr [4 x [1024 x i32]], ptr %reg_1, i32 0, i32 0, i32 3
	store i32 %reg_8, ptr %reg_9
	%reg_10 = add i32 5, 0
	%reg_11 = getelementptr [4 x [1024 x i32]], ptr %reg_1, i32 0, i32 0, i32 4
	store i32 %reg_10, ptr %reg_11
	%reg_12 = add i32 6, 0
	%reg_13 = getelementptr [4 x [1024 x i32]], ptr %reg_1, i32 0, i32 0, i32 5
	store i32 %reg_12, ptr %reg_13
	call void @llvm.memset.p0.i32(ptr %reg_14, i8 0, i32 16384, i1 0)
	%reg_15 = add i32 1, 0
	%reg_16 = getelementptr [1024 x [4 x i32]], ptr %reg_14, i32 0, i32 0, i32 0
	store i32 %reg_15, ptr %reg_16
	%reg_17 = add i32 2, 0
	%reg_18 = getelementptr [1024 x [4 x i32]], ptr %reg_14, i32 0, i32 0, i32 1
	store i32 %reg_17, ptr %reg_18
	%reg_19 = add i32 3, 0
	%reg_20 = getelementptr [1024 x [4 x i32]], ptr %reg_14, i32 0, i32 0, i32 2
	store i32 %reg_19, ptr %reg_20
	%reg_21 = add i32 4, 0
	%reg_22 = getelementptr [1024 x [4 x i32]], ptr %reg_14, i32 0, i32 0, i32 3
	store i32 %reg_21, ptr %reg_22
	%reg_23 = add i32 0, 0
	%reg_24 = getelementptr [1024 x [4 x i32]], ptr %reg_14, i32 0, i32 %reg_23
	%reg_25 = load i32, ptr %reg_24
	%reg_26 = call i32 @f1(i32 %reg_25)
	call void @putint(i32 %reg_26)
	%reg_27 = add i32 10, 0
	call void @putch(i32 %reg_27)
	%reg_28 = add i32 2, 0
	%reg_29 = add i32 0, 0
	%reg_30 = getelementptr [1024 x [4 x i32]], ptr %reg_14, i32 0, i32 %reg_28, i32 %reg_29
	%reg_31 = load i32, ptr %reg_30
	ret i32 %reg_31
}
