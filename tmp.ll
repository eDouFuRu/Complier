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
define i32 @func(i32 %reg_1, ptr %reg_2, i32 %reg_3, ptr %reg_4, i32 %reg_5, i32 %reg_6, ptr %reg_7, i32 %reg_8, i32 %reg_9)
{
Block0:
	%reg_19 = alloca i32
	%reg_18 = alloca i32
	%reg_17 = alloca i32
	%reg_16 = alloca ptr
	%reg_15 = alloca i32
	%reg_14 = alloca i32
	%reg_13 = alloca ptr
	%reg_12 = alloca i32
	%reg_11 = alloca ptr
	%reg_10 = alloca i32
	store i32 %reg_1, ptr %reg_10
	store ptr %reg_2, ptr %reg_11
	store i32 %reg_3, ptr %reg_12
	store ptr %reg_4, ptr %reg_13
	store i32 %reg_5, ptr %reg_14
	store i32 %reg_6, ptr %reg_15
	store ptr %reg_7, ptr %reg_16
	store i32 %reg_8, ptr %reg_17
	store i32 %reg_9, ptr %reg_18
	%reg_20 = add i32 0, 0
	store i32 %reg_20, ptr %reg_19
	br label %Block1
Block1:
	%reg_21 = load i32, ptr %reg_19
	%reg_22 = add i32 10, 0
	%reg_23 = icmp slt i32 %reg_21, %reg_22
	br i1 %reg_23, label %Block2, label %Block3
Block2:
	%reg_24 = load ptr, ptr %reg_11
	%reg_25 = load i32, ptr %reg_10
	%reg_26 = load i32, ptr %reg_19
	%reg_27 = getelementptr [59 x i32], ptr %reg_24, i32 %reg_25, i32 %reg_26
	%reg_28 = load i32, ptr %reg_27
	call void @putint(i32 %reg_28)
	%reg_29 = load i32, ptr %reg_19
	%reg_30 = add i32 1, 0
	%reg_31 = add i32 %reg_29, %reg_30
	store i32 %reg_31, ptr %reg_19
	%reg_32 = load i32, ptr %reg_19
	br label %Block1
Block3:
	%reg_33 = add i32 10, 0
	call void @putch(i32 %reg_33)
	%reg_34 = load ptr, ptr %reg_13
	%reg_35 = load i32, ptr %reg_12
	%reg_36 = getelementptr i32, ptr %reg_34, i32 %reg_35
	%reg_37 = load i32, ptr %reg_36
	call void @putint(i32 %reg_37)
	%reg_38 = add i32 10, 0
	call void @putch(i32 %reg_38)
	br label %Block4
Block4:
	%reg_39 = load i32, ptr %reg_18
	%reg_40 = add i32 10, 0
	%reg_41 = icmp slt i32 %reg_39, %reg_40
	br i1 %reg_41, label %Block5, label %Block6
Block5:
	%reg_42 = load ptr, ptr %reg_16
	%reg_43 = load i32, ptr %reg_18
	%reg_44 = getelementptr i32, ptr %reg_42, i32 %reg_43
	%reg_45 = load i32, ptr %reg_17
	%reg_46 = add i32 128875, 0
	%reg_47 = mul i32 %reg_45, %reg_46
	%reg_48 = add i32 3724, 0
	%reg_49 = srem i32 %reg_47, %reg_48
	store i32 %reg_49, ptr %reg_44
	%reg_50 = load i32, ptr %reg_44
	%reg_51 = load i32, ptr %reg_18
	%reg_52 = add i32 1, 0
	%reg_53 = add i32 %reg_51, %reg_52
	store i32 %reg_53, ptr %reg_18
	%reg_54 = load i32, ptr %reg_18
	%reg_55 = load i32, ptr %reg_17
	%reg_56 = add i32 7, 0
	%reg_57 = add i32 %reg_55, %reg_56
	store i32 %reg_57, ptr %reg_17
	%reg_58 = load i32, ptr %reg_17
	br label %Block4
Block6:
	%reg_59 = load i32, ptr %reg_14
	%reg_60 = load i32, ptr %reg_15
	%reg_61 = add i32 %reg_59, %reg_60
	ret i32 %reg_61
}

define i32 @main()
{
Block0:
	%reg_48 = alloca i32
	%reg_2 = alloca [53 x [59 x i32]]
	%reg_1 = alloca [61 x [67 x i32]]
	call void @llvm.memset.p0.i32(ptr %reg_1, i8 0, i32 16348, i1 0)
	call void @llvm.memset.p0.i32(ptr %reg_2, i8 0, i32 12508, i1 0)
	%reg_3 = add i32 17, 0
	%reg_4 = add i32 1, 0
	%reg_5 = getelementptr [61 x [67 x i32]], ptr %reg_1, i32 0, i32 %reg_3, i32 %reg_4
	%reg_6 = add i32 6, 0
	store i32 %reg_6, ptr %reg_5
	%reg_7 = load i32, ptr %reg_5
	%reg_8 = add i32 17, 0
	%reg_9 = add i32 3, 0
	%reg_10 = getelementptr [61 x [67 x i32]], ptr %reg_1, i32 0, i32 %reg_8, i32 %reg_9
	%reg_11 = add i32 7, 0
	store i32 %reg_11, ptr %reg_10
	%reg_12 = load i32, ptr %reg_10
	%reg_13 = add i32 17, 0
	%reg_14 = add i32 4, 0
	%reg_15 = getelementptr [61 x [67 x i32]], ptr %reg_1, i32 0, i32 %reg_13, i32 %reg_14
	%reg_16 = add i32 4, 0
	store i32 %reg_16, ptr %reg_15
	%reg_17 = load i32, ptr %reg_15
	%reg_18 = add i32 17, 0
	%reg_19 = add i32 7, 0
	%reg_20 = getelementptr [61 x [67 x i32]], ptr %reg_1, i32 0, i32 %reg_18, i32 %reg_19
	%reg_21 = add i32 9, 0
	store i32 %reg_21, ptr %reg_20
	%reg_22 = load i32, ptr %reg_20
	%reg_23 = add i32 17, 0
	%reg_24 = add i32 11, 0
	%reg_25 = getelementptr [61 x [67 x i32]], ptr %reg_1, i32 0, i32 %reg_23, i32 %reg_24
	%reg_26 = add i32 11, 0
	store i32 %reg_26, ptr %reg_25
	%reg_27 = load i32, ptr %reg_25
	%reg_28 = add i32 6, 0
	%reg_29 = add i32 1, 0
	%reg_30 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_28, i32 %reg_29
	%reg_31 = add i32 1, 0
	store i32 %reg_31, ptr %reg_30
	%reg_32 = load i32, ptr %reg_30
	%reg_33 = add i32 6, 0
	%reg_34 = add i32 2, 0
	%reg_35 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_33, i32 %reg_34
	%reg_36 = add i32 2, 0
	store i32 %reg_36, ptr %reg_35
	%reg_37 = load i32, ptr %reg_35
	%reg_38 = add i32 6, 0
	%reg_39 = add i32 3, 0
	%reg_40 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_38, i32 %reg_39
	%reg_41 = add i32 3, 0
	store i32 %reg_41, ptr %reg_40
	%reg_42 = load i32, ptr %reg_40
	%reg_43 = add i32 6, 0
	%reg_44 = add i32 9, 0
	%reg_45 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_43, i32 %reg_44
	%reg_46 = add i32 9, 0
	store i32 %reg_46, ptr %reg_45
	%reg_47 = load i32, ptr %reg_45
	%reg_49 = add i32 0, 0
	store i32 %reg_49, ptr %reg_48
	%reg_50 = add i32 17, 0
	%reg_51 = add i32 1, 0
	%reg_52 = getelementptr [61 x [67 x i32]], ptr %reg_1, i32 0, i32 %reg_50, i32 %reg_51
	%reg_53 = load i32, ptr %reg_52
	%reg_54 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 0, i32 0
	%reg_55 = add i32 17, 0
	%reg_56 = add i32 3, 0
	%reg_57 = getelementptr [61 x [67 x i32]], ptr %reg_1, i32 0, i32 %reg_55, i32 %reg_56
	%reg_58 = load i32, ptr %reg_57
	%reg_59 = add i32 17, 0
	%reg_60 = getelementptr [61 x [67 x i32]], ptr %reg_1, i32 0, i32 %reg_59
	%reg_61 = load i32, ptr %reg_60
	%reg_62 = getelementptr [67 x i32], ptr %reg_60, i32 0, i32 0
	%reg_63 = add i32 6, 0
	%reg_64 = add i32 3, 0
	%reg_65 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_63, i32 %reg_64
	%reg_66 = load i32, ptr %reg_65
	%reg_67 = add i32 6, 0
	%reg_68 = add i32 0, 0
	%reg_69 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_67, i32 %reg_68
	%reg_70 = load i32, ptr %reg_69
	%reg_71 = add i32 6, 0
	%reg_72 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_71
	%reg_73 = load i32, ptr %reg_72
	%reg_74 = getelementptr [59 x i32], ptr %reg_72, i32 0, i32 0
	%reg_75 = add i32 34, 0
	%reg_76 = add i32 4, 0
	%reg_77 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_75, i32 %reg_76
	%reg_78 = load i32, ptr %reg_77
	%reg_79 = add i32 51, 0
	%reg_80 = add i32 18, 0
	%reg_81 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_79, i32 %reg_80
	%reg_82 = load i32, ptr %reg_81
	%reg_83 = call i32 @func(i32 %reg_53, ptr %reg_54, i32 %reg_58, ptr %reg_62, i32 %reg_66, i32 %reg_70, ptr %reg_74, i32 %reg_78, i32 %reg_82)
	%reg_84 = add i32 3, 0
	%reg_85 = mul i32 %reg_83, %reg_84
	store i32 %reg_85, ptr %reg_48
	%reg_86 = load i32, ptr %reg_48
	br label %Block1
Block1:
	%reg_87 = load i32, ptr %reg_48
	%reg_88 = add i32 0, 0
	%reg_89 = icmp sge i32 %reg_87, %reg_88
	br i1 %reg_89, label %Block2, label %Block3
Block2:
	%reg_90 = add i32 6, 0
	%reg_91 = load i32, ptr %reg_48
	%reg_92 = getelementptr [53 x [59 x i32]], ptr %reg_2, i32 0, i32 %reg_90, i32 %reg_91
	%reg_93 = load i32, ptr %reg_92
	call void @putint(i32 %reg_93)
	%reg_94 = add i32 32, 0
	call void @putch(i32 %reg_94)
	%reg_95 = load i32, ptr %reg_48
	%reg_96 = add i32 1, 0
	%reg_97 = sub i32 %reg_95, %reg_96
	store i32 %reg_97, ptr %reg_48
	%reg_98 = load i32, ptr %reg_48
	br label %Block1
Block3:
	%reg_99 = add i32 10, 0
	call void @putch(i32 %reg_99)
	%reg_100 = add i32 0, 0
	ret i32 %reg_100
}
