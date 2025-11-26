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
define i32 @exgcd(i32 %reg_1, i32 %reg_2, ptr %reg_3, ptr %reg_4)
{
Block0:
	%reg_31 = alloca i32
	%reg_23 = alloca i32
	%reg_8 = alloca ptr
	%reg_7 = alloca ptr
	%reg_6 = alloca i32
	%reg_5 = alloca i32
	store i32 %reg_1, ptr %reg_5
	store i32 %reg_2, ptr %reg_6
	store ptr %reg_3, ptr %reg_7
	store ptr %reg_4, ptr %reg_8
	%reg_9 = load i32, ptr %reg_6
	%reg_10 = add i32 0, 0
	%reg_11 = icmp eq i32 %reg_9, %reg_10
	br i1 %reg_11, label %Block1, label %Block2
Block1:
	%reg_12 = load ptr, ptr %reg_7
	%reg_13 = add i32 0, 0
	%reg_14 = getelementptr i32, ptr %reg_12, i32 %reg_13
	%reg_15 = add i32 1, 0
	store i32 %reg_15, ptr %reg_14
	%reg_16 = load i32, ptr %reg_14
	%reg_17 = load ptr, ptr %reg_8
	%reg_18 = add i32 0, 0
	%reg_19 = getelementptr i32, ptr %reg_17, i32 %reg_18
	%reg_20 = add i32 0, 0
	store i32 %reg_20, ptr %reg_19
	%reg_21 = load i32, ptr %reg_19
	%reg_22 = load i32, ptr %reg_5
	ret i32 %reg_22
Block2:
	%reg_24 = load i32, ptr %reg_6
	%reg_25 = load i32, ptr %reg_5
	%reg_26 = load i32, ptr %reg_6
	%reg_27 = srem i32 %reg_25, %reg_26
	%reg_28 = load ptr, ptr %reg_7
	%reg_29 = load ptr, ptr %reg_8
	%reg_30 = call i32 @exgcd(i32 %reg_24, i32 %reg_27, ptr %reg_28, ptr %reg_29)
	store i32 %reg_30, ptr %reg_23
	%reg_32 = load ptr, ptr %reg_7
	%reg_33 = add i32 0, 0
	%reg_34 = getelementptr i32, ptr %reg_32, i32 %reg_33
	%reg_35 = load i32, ptr %reg_34
	store i32 %reg_35, ptr %reg_31
	%reg_36 = load ptr, ptr %reg_7
	%reg_37 = add i32 0, 0
	%reg_38 = getelementptr i32, ptr %reg_36, i32 %reg_37
	%reg_39 = load ptr, ptr %reg_8
	%reg_40 = add i32 0, 0
	%reg_41 = getelementptr i32, ptr %reg_39, i32 %reg_40
	%reg_42 = load i32, ptr %reg_41
	store i32 %reg_42, ptr %reg_38
	%reg_43 = load i32, ptr %reg_38
	%reg_44 = load ptr, ptr %reg_8
	%reg_45 = add i32 0, 0
	%reg_46 = getelementptr i32, ptr %reg_44, i32 %reg_45
	%reg_47 = load i32, ptr %reg_31
	%reg_48 = load i32, ptr %reg_5
	%reg_49 = load i32, ptr %reg_6
	%reg_50 = sdiv i32 %reg_48, %reg_49
	%reg_51 = load ptr, ptr %reg_8
	%reg_52 = add i32 0, 0
	%reg_53 = getelementptr i32, ptr %reg_51, i32 %reg_52
	%reg_54 = load i32, ptr %reg_53
	%reg_55 = mul i32 %reg_50, %reg_54
	%reg_56 = sub i32 %reg_47, %reg_55
	store i32 %reg_56, ptr %reg_46
	%reg_57 = load i32, ptr %reg_46
	%reg_58 = load i32, ptr %reg_23
	ret i32 %reg_58
Block3:
	ret i32 0
}

define i32 @main()
{
Block0:
	%reg_8 = alloca [1 x i32]
	%reg_5 = alloca [1 x i32]
	%reg_3 = alloca i32
	%reg_1 = alloca i32
	%reg_2 = add i32 7, 0
	store i32 %reg_2, ptr %reg_1
	%reg_4 = add i32 15, 0
	store i32 %reg_4, ptr %reg_3
	call void @llvm.memset.p0.i32(ptr %reg_5, i8 0, i32 4, i1 0)
	%reg_6 = add i32 1, 0
	%reg_7 = getelementptr [1 x i32], ptr %reg_5, i32 0, i32 0
	store i32 %reg_6, ptr %reg_7
	call void @llvm.memset.p0.i32(ptr %reg_8, i8 0, i32 4, i1 0)
	%reg_9 = add i32 1, 0
	%reg_10 = getelementptr [1 x i32], ptr %reg_8, i32 0, i32 0
	store i32 %reg_9, ptr %reg_10
	%reg_11 = load i32, ptr %reg_1
	%reg_12 = load i32, ptr %reg_3
	%reg_13 = getelementptr [1 x i32], ptr %reg_5, i32 0, i32 0
	%reg_14 = getelementptr [1 x i32], ptr %reg_8, i32 0, i32 0
	%reg_15 = call i32 @exgcd(i32 %reg_11, i32 %reg_12, ptr %reg_13, ptr %reg_14)
	%reg_16 = add i32 0, 0
	%reg_17 = getelementptr [1 x i32], ptr %reg_5, i32 0, i32 %reg_16
	%reg_18 = add i32 0, 0
	%reg_19 = getelementptr [1 x i32], ptr %reg_5, i32 0, i32 %reg_18
	%reg_20 = load i32, ptr %reg_19
	%reg_21 = load i32, ptr %reg_3
	%reg_22 = srem i32 %reg_20, %reg_21
	%reg_23 = load i32, ptr %reg_3
	%reg_24 = add i32 %reg_22, %reg_23
	%reg_25 = load i32, ptr %reg_3
	%reg_26 = srem i32 %reg_24, %reg_25
	store i32 %reg_26, ptr %reg_17
	%reg_27 = load i32, ptr %reg_17
	%reg_28 = add i32 0, 0
	%reg_29 = getelementptr [1 x i32], ptr %reg_5, i32 0, i32 %reg_28
	%reg_30 = load i32, ptr %reg_29
	call void @putint(i32 %reg_30)
	%reg_31 = add i32 0, 0
	ret i32 %reg_31
}
