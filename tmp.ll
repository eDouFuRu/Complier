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
@n = global i32 0

; Function Definitions
define i32 @insertsort(ptr %reg_1)
{
Block0:
	%reg_17 = alloca i32
	%reg_10 = alloca i32
	%reg_3 = alloca i32
	%reg_2 = alloca ptr
	store ptr %reg_1, ptr %reg_2
	%reg_4 = add i32 0, 0
	store i32 %reg_4, ptr %reg_3
	%reg_5 = add i32 1, 0
	store i32 %reg_5, ptr %reg_3
	%reg_6 = load i32, ptr %reg_3
	br label %Block1
Block1:
	%reg_7 = load i32, ptr %reg_3
	%reg_8 = load i32, ptr @n
	%reg_9 = icmp slt i32 %reg_7, %reg_8
	br i1 %reg_9, label %Block2, label %Block3
Block2:
	%reg_11 = add i32 0, 0
	store i32 %reg_11, ptr %reg_10
	%reg_12 = load ptr, ptr %reg_2
	%reg_13 = load i32, ptr %reg_3
	%reg_14 = getelementptr i32, ptr %reg_12, i32 %reg_13
	%reg_15 = load i32, ptr %reg_14
	store i32 %reg_15, ptr %reg_10
	%reg_16 = load i32, ptr %reg_10
	%reg_18 = add i32 0, 0
	store i32 %reg_18, ptr %reg_17
	%reg_19 = load i32, ptr %reg_3
	%reg_20 = add i32 1, 0
	%reg_21 = sub i32 %reg_19, %reg_20
	store i32 %reg_21, ptr %reg_17
	%reg_22 = load i32, ptr %reg_17
	br label %Block4
Block3:
	%reg_59 = add i32 0, 0
	ret i32 %reg_59
Block4:
	%reg_23 = load i32, ptr %reg_17
	%reg_24 = add i32 1, 0
	%reg_25 = sub i32 0, %reg_24
	%reg_26 = icmp sgt i32 %reg_23, %reg_25
	br i1 %reg_26, label %Block7, label %Block8
Block5:
	%reg_34 = load ptr, ptr %reg_2
	%reg_35 = load i32, ptr %reg_17
	%reg_36 = add i32 1, 0
	%reg_37 = add i32 %reg_35, %reg_36
	%reg_38 = getelementptr i32, ptr %reg_34, i32 %reg_37
	%reg_39 = load ptr, ptr %reg_2
	%reg_40 = load i32, ptr %reg_17
	%reg_41 = getelementptr i32, ptr %reg_39, i32 %reg_40
	%reg_42 = load i32, ptr %reg_41
	store i32 %reg_42, ptr %reg_38
	%reg_43 = load i32, ptr %reg_38
	%reg_44 = load i32, ptr %reg_17
	%reg_45 = add i32 1, 0
	%reg_46 = sub i32 %reg_44, %reg_45
	store i32 %reg_46, ptr %reg_17
	%reg_47 = load i32, ptr %reg_17
	br label %Block4
Block6:
	%reg_48 = load ptr, ptr %reg_2
	%reg_49 = load i32, ptr %reg_17
	%reg_50 = add i32 1, 0
	%reg_51 = add i32 %reg_49, %reg_50
	%reg_52 = getelementptr i32, ptr %reg_48, i32 %reg_51
	%reg_53 = load i32, ptr %reg_10
	store i32 %reg_53, ptr %reg_52
	%reg_54 = load i32, ptr %reg_52
	%reg_55 = load i32, ptr %reg_3
	%reg_56 = add i32 1, 0
	%reg_57 = add i32 %reg_55, %reg_56
	store i32 %reg_57, ptr %reg_3
	%reg_58 = load i32, ptr %reg_3
	br label %Block1
Block7:
	%reg_27 = load i32, ptr %reg_10
	%reg_28 = load ptr, ptr %reg_2
	%reg_29 = load i32, ptr %reg_17
	%reg_30 = getelementptr i32, ptr %reg_28, i32 %reg_29
	%reg_31 = load i32, ptr %reg_30
	%reg_32 = icmp slt i32 %reg_27, %reg_31
	br label %Block8
Block8:
	%reg_33 = phi i1 [ 0, %Block4 ], [ %reg_32, %Block7 ]
	br i1 %reg_33, label %Block5, label %Block6
}

define i32 @main()
{
Block0:
	%reg_52 = alloca i32
	%reg_44 = alloca i32
	%reg_3 = alloca [10 x i32]
	%reg_1 = add i32 10, 0
	store i32 %reg_1, ptr @n
	%reg_2 = load i32, ptr @n
	call void @llvm.memset.p0.i32(ptr %reg_3, i8 0, i32 40, i1 0)
	%reg_4 = add i32 0, 0
	%reg_5 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_4
	%reg_6 = add i32 4, 0
	store i32 %reg_6, ptr %reg_5
	%reg_7 = load i32, ptr %reg_5
	%reg_8 = add i32 1, 0
	%reg_9 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_8
	%reg_10 = add i32 3, 0
	store i32 %reg_10, ptr %reg_9
	%reg_11 = load i32, ptr %reg_9
	%reg_12 = add i32 2, 0
	%reg_13 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_12
	%reg_14 = add i32 9, 0
	store i32 %reg_14, ptr %reg_13
	%reg_15 = load i32, ptr %reg_13
	%reg_16 = add i32 3, 0
	%reg_17 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_16
	%reg_18 = add i32 2, 0
	store i32 %reg_18, ptr %reg_17
	%reg_19 = load i32, ptr %reg_17
	%reg_20 = add i32 4, 0
	%reg_21 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_20
	%reg_22 = add i32 0, 0
	store i32 %reg_22, ptr %reg_21
	%reg_23 = load i32, ptr %reg_21
	%reg_24 = add i32 5, 0
	%reg_25 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_24
	%reg_26 = add i32 1, 0
	store i32 %reg_26, ptr %reg_25
	%reg_27 = load i32, ptr %reg_25
	%reg_28 = add i32 6, 0
	%reg_29 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_28
	%reg_30 = add i32 6, 0
	store i32 %reg_30, ptr %reg_29
	%reg_31 = load i32, ptr %reg_29
	%reg_32 = add i32 7, 0
	%reg_33 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_32
	%reg_34 = add i32 5, 0
	store i32 %reg_34, ptr %reg_33
	%reg_35 = load i32, ptr %reg_33
	%reg_36 = add i32 8, 0
	%reg_37 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_36
	%reg_38 = add i32 7, 0
	store i32 %reg_38, ptr %reg_37
	%reg_39 = load i32, ptr %reg_37
	%reg_40 = add i32 9, 0
	%reg_41 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_40
	%reg_42 = add i32 8, 0
	store i32 %reg_42, ptr %reg_41
	%reg_43 = load i32, ptr %reg_41
	%reg_45 = add i32 0, 0
	store i32 %reg_45, ptr %reg_44
	%reg_46 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 0
	%reg_47 = call i32 @insertsort(ptr %reg_46)
	store i32 %reg_47, ptr %reg_44
	%reg_48 = load i32, ptr %reg_44
	br label %Block1
Block1:
	%reg_49 = load i32, ptr %reg_44
	%reg_50 = load i32, ptr @n
	%reg_51 = icmp slt i32 %reg_49, %reg_50
	br i1 %reg_51, label %Block2, label %Block3
Block2:
	%reg_53 = add i32 0, 0
	store i32 %reg_53, ptr %reg_52
	%reg_54 = load i32, ptr %reg_44
	%reg_55 = getelementptr [10 x i32], ptr %reg_3, i32 0, i32 %reg_54
	%reg_56 = load i32, ptr %reg_55
	store i32 %reg_56, ptr %reg_52
	%reg_57 = load i32, ptr %reg_52
	%reg_58 = load i32, ptr %reg_52
	call void @putint(i32 %reg_58)
	%reg_59 = add i32 10, 0
	store i32 %reg_59, ptr %reg_52
	%reg_60 = load i32, ptr %reg_52
	%reg_61 = load i32, ptr %reg_52
	call void @putch(i32 %reg_61)
	%reg_62 = load i32, ptr %reg_44
	%reg_63 = add i32 1, 0
	%reg_64 = add i32 %reg_62, %reg_63
	store i32 %reg_64, ptr %reg_44
	%reg_65 = load i32, ptr %reg_44
	br label %Block1
Block3:
	%reg_66 = add i32 0, 0
	ret i32 %reg_66
}
