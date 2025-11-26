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
@N = global i32 100005
@inf = global i32 1000000000
@data = global [100005 x i32] zeroinitializer
@ch = global [100005 x [2 x i32]] zeroinitializer
@fa = global [100005 x i32] zeroinitializer
@siz = global [100005 x i32] zeroinitializer
@root = global i32 0
@tag = global [100005 x i32] zeroinitializer
@tot = global i32 0
@a = global [100005 x i32] zeroinitializer
@cnt = global [100005 x i32] zeroinitializer

; Function Definitions
define i32 @eq(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_4 = alloca i32
	%reg_3 = alloca i32
	store i32 %reg_1, ptr %reg_3
	store i32 %reg_2, ptr %reg_4
	%reg_5 = load i32, ptr %reg_3
	%reg_6 = load i32, ptr %reg_4
	%reg_7 = icmp eq i32 %reg_5, %reg_6
	br i1 %reg_7, label %Block1, label %Block2
Block1:
	%reg_8 = add i32 1, 0
	ret i32 %reg_8
Block2:
	%reg_9 = add i32 0, 0
	ret i32 %reg_9
}

define i32 @son(i32 %reg_1)
{
Block0:
	%reg_2 = alloca i32
	store i32 %reg_1, ptr %reg_2
	%reg_3 = load i32, ptr %reg_2
	%reg_4 = load i32, ptr %reg_2
	%reg_5 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_4
	%reg_6 = load i32, ptr %reg_5
	%reg_7 = add i32 1, 0
	%reg_8 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_6, i32 %reg_7
	%reg_9 = load i32, ptr %reg_8
	%reg_10 = call i32 @eq(i32 %reg_3, i32 %reg_9)
	ret i32 %reg_10
}

define void @push_up(i32 %reg_1)
{
Block0:
	%reg_2 = alloca i32
	store i32 %reg_1, ptr %reg_2
	%reg_3 = load i32, ptr %reg_2
	%reg_4 = getelementptr [100005 x i32], ptr @siz, i32 0, i32 %reg_3
	%reg_5 = load i32, ptr %reg_2
	%reg_6 = add i32 0, 0
	%reg_7 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_5, i32 %reg_6
	%reg_8 = load i32, ptr %reg_7
	%reg_9 = getelementptr [100005 x i32], ptr @siz, i32 0, i32 %reg_8
	%reg_10 = load i32, ptr %reg_9
	%reg_11 = load i32, ptr %reg_2
	%reg_12 = add i32 1, 0
	%reg_13 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_11, i32 %reg_12
	%reg_14 = load i32, ptr %reg_13
	%reg_15 = getelementptr [100005 x i32], ptr @siz, i32 0, i32 %reg_14
	%reg_16 = load i32, ptr %reg_15
	%reg_17 = add i32 %reg_10, %reg_16
	%reg_18 = load i32, ptr %reg_2
	%reg_19 = getelementptr [100005 x i32], ptr @cnt, i32 0, i32 %reg_18
	%reg_20 = load i32, ptr %reg_19
	%reg_21 = add i32 %reg_17, %reg_20
	store i32 %reg_21, ptr %reg_4
	%reg_22 = load i32, ptr %reg_4
	ret void
}

define i32 @xor_01(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_4 = alloca i32
	%reg_3 = alloca i32
	store i32 %reg_1, ptr %reg_3
	store i32 %reg_2, ptr %reg_4
	%reg_5 = load i32, ptr %reg_3
	%reg_6 = add i32 1, 0
	%reg_7 = icmp eq i32 %reg_5, %reg_6
	br i1 %reg_7, label %Block4, label %Block5
Block1:
	%reg_12 = add i32 0, 0
	ret i32 %reg_12
Block2:
	%reg_13 = load i32, ptr %reg_3
	%reg_14 = add i32 0, 0
	%reg_15 = icmp eq i32 %reg_13, %reg_14
	br i1 %reg_15, label %Block9, label %Block10
Block3:
	ret i32 0
Block4:
	%reg_8 = load i32, ptr %reg_4
	%reg_9 = add i32 1, 0
	%reg_10 = icmp eq i32 %reg_8, %reg_9
	br label %Block5
Block5:
	%reg_11 = phi i1 [ %reg_10, %Block4 ], [ 0, %Block0 ]
	br i1 %reg_11, label %Block1, label %Block2
Block6:
	%reg_20 = add i32 0, 0
	ret i32 %reg_20
Block7:
	%reg_21 = add i32 1, 0
	ret i32 %reg_21
Block8:
	br label %Block3
Block9:
	%reg_16 = load i32, ptr %reg_4
	%reg_17 = add i32 0, 0
	%reg_18 = icmp eq i32 %reg_16, %reg_17
	br label %Block10
Block10:
	%reg_19 = phi i1 [ 0, %Block2 ], [ %reg_18, %Block9 ]
	br i1 %reg_19, label %Block6, label %Block7
}

define void @push_down(i32 %reg_1)
{
Block0:
	%reg_28 = alloca i32
	%reg_13 = alloca i32
	%reg_8 = alloca i32
	%reg_2 = alloca i32
	store i32 %reg_1, ptr %reg_2
	%reg_3 = load i32, ptr %reg_2
	%reg_4 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_3
	%reg_5 = load i32, ptr %reg_4
	%reg_6 = add i32 0, 0
	%reg_7 = icmp eq i32 %reg_5, %reg_6
	br i1 %reg_7, label %Block1, label %Block2
Block1:
	ret void
Block2:
	%reg_9 = load i32, ptr %reg_2
	%reg_10 = add i32 0, 0
	%reg_11 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_9, i32 %reg_10
	%reg_12 = load i32, ptr %reg_11
	store i32 %reg_12, ptr %reg_8
	%reg_14 = load i32, ptr %reg_2
	%reg_15 = add i32 1, 0
	%reg_16 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_14, i32 %reg_15
	%reg_17 = load i32, ptr %reg_16
	store i32 %reg_17, ptr %reg_13
	%reg_18 = load i32, ptr %reg_8
	%reg_19 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_18
	%reg_20 = load i32, ptr %reg_8
	%reg_21 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_20
	%reg_22 = load i32, ptr %reg_21
	%reg_23 = load i32, ptr %reg_2
	%reg_24 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_23
	%reg_25 = load i32, ptr %reg_24
	%reg_26 = call i32 @xor_01(i32 %reg_22, i32 %reg_25)
	store i32 %reg_26, ptr %reg_19
	%reg_27 = load i32, ptr %reg_19
	%reg_29 = load i32, ptr %reg_8
	%reg_30 = add i32 0, 0
	%reg_31 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_29, i32 %reg_30
	%reg_32 = load i32, ptr %reg_31
	store i32 %reg_32, ptr %reg_28
	%reg_33 = load i32, ptr %reg_8
	%reg_34 = add i32 0, 0
	%reg_35 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_33, i32 %reg_34
	%reg_36 = load i32, ptr %reg_8
	%reg_37 = add i32 1, 0
	%reg_38 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_36, i32 %reg_37
	%reg_39 = load i32, ptr %reg_38
	store i32 %reg_39, ptr %reg_35
	%reg_40 = load i32, ptr %reg_35
	%reg_41 = load i32, ptr %reg_8
	%reg_42 = add i32 1, 0
	%reg_43 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_41, i32 %reg_42
	%reg_44 = load i32, ptr %reg_28
	store i32 %reg_44, ptr %reg_43
	%reg_45 = load i32, ptr %reg_43
	%reg_46 = load i32, ptr %reg_13
	%reg_47 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_46
	%reg_48 = load i32, ptr %reg_13
	%reg_49 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_48
	%reg_50 = load i32, ptr %reg_49
	%reg_51 = load i32, ptr %reg_2
	%reg_52 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_51
	%reg_53 = load i32, ptr %reg_52
	%reg_54 = call i32 @xor_01(i32 %reg_50, i32 %reg_53)
	store i32 %reg_54, ptr %reg_47
	%reg_55 = load i32, ptr %reg_47
	%reg_56 = load i32, ptr %reg_13
	%reg_57 = add i32 0, 0
	%reg_58 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_56, i32 %reg_57
	%reg_59 = load i32, ptr %reg_58
	store i32 %reg_59, ptr %reg_28
	%reg_60 = load i32, ptr %reg_28
	%reg_61 = load i32, ptr %reg_13
	%reg_62 = add i32 0, 0
	%reg_63 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_61, i32 %reg_62
	%reg_64 = load i32, ptr %reg_13
	%reg_65 = add i32 1, 0
	%reg_66 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_64, i32 %reg_65
	%reg_67 = load i32, ptr %reg_66
	store i32 %reg_67, ptr %reg_63
	%reg_68 = load i32, ptr %reg_63
	%reg_69 = load i32, ptr %reg_13
	%reg_70 = add i32 1, 0
	%reg_71 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_69, i32 %reg_70
	%reg_72 = load i32, ptr %reg_28
	store i32 %reg_72, ptr %reg_71
	%reg_73 = load i32, ptr %reg_71
	%reg_74 = load i32, ptr %reg_2
	%reg_75 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_74
	%reg_76 = add i32 0, 0
	store i32 %reg_76, ptr %reg_75
	%reg_77 = load i32, ptr %reg_75
	ret void
}

define void @rotate(i32 %reg_1)
{
Block0:
	%reg_17 = alloca i32
	%reg_14 = alloca i32
	%reg_11 = alloca i32
	%reg_7 = alloca i32
	%reg_3 = alloca i32
	%reg_2 = alloca i32
	store i32 %reg_1, ptr %reg_2
	%reg_4 = load i32, ptr %reg_2
	%reg_5 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_4
	%reg_6 = load i32, ptr %reg_5
	store i32 %reg_6, ptr %reg_3
	%reg_8 = load i32, ptr %reg_3
	%reg_9 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_8
	%reg_10 = load i32, ptr %reg_9
	store i32 %reg_10, ptr %reg_7
	%reg_12 = load i32, ptr %reg_2
	%reg_13 = call i32 @son(i32 %reg_12)
	store i32 %reg_13, ptr %reg_11
	%reg_15 = load i32, ptr %reg_3
	%reg_16 = call i32 @son(i32 %reg_15)
	store i32 %reg_16, ptr %reg_14
	%reg_18 = load i32, ptr %reg_2
	%reg_19 = load i32, ptr %reg_11
	%reg_20 = icmp eq i32 %reg_19, 0
	%reg_21 = zext i1 %reg_20 to i32
	%reg_22 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_18, i32 %reg_21
	%reg_23 = load i32, ptr %reg_22
	store i32 %reg_23, ptr %reg_17
	%reg_24 = load i32, ptr %reg_3
	call void @push_down(i32 %reg_24)
	%reg_25 = load i32, ptr %reg_2
	call void @push_down(i32 %reg_25)
	%reg_26 = load i32, ptr %reg_7
	%reg_27 = icmp ne i32 %reg_26, 0
	br i1 %reg_27, label %Block1, label %Block2
Block1:
	%reg_28 = load i32, ptr %reg_7
	%reg_29 = load i32, ptr %reg_14
	%reg_30 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_28, i32 %reg_29
	%reg_31 = load i32, ptr %reg_2
	store i32 %reg_31, ptr %reg_30
	%reg_32 = load i32, ptr %reg_30
	br label %Block3
Block2:
	%reg_33 = load i32, ptr %reg_2
	store i32 %reg_33, ptr @root
	%reg_34 = load i32, ptr @root
	br label %Block3
Block3:
	%reg_35 = load i32, ptr %reg_2
	%reg_36 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_35
	%reg_37 = load i32, ptr %reg_7
	store i32 %reg_37, ptr %reg_36
	%reg_38 = load i32, ptr %reg_36
	%reg_39 = load i32, ptr %reg_2
	%reg_40 = load i32, ptr %reg_11
	%reg_41 = icmp eq i32 %reg_40, 0
	%reg_42 = zext i1 %reg_41 to i32
	%reg_43 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_39, i32 %reg_42
	%reg_44 = load i32, ptr %reg_3
	store i32 %reg_44, ptr %reg_43
	%reg_45 = load i32, ptr %reg_43
	%reg_46 = load i32, ptr %reg_3
	%reg_47 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_46
	%reg_48 = load i32, ptr %reg_2
	store i32 %reg_48, ptr %reg_47
	%reg_49 = load i32, ptr %reg_47
	%reg_50 = load i32, ptr %reg_3
	%reg_51 = load i32, ptr %reg_11
	%reg_52 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_50, i32 %reg_51
	%reg_53 = load i32, ptr %reg_17
	store i32 %reg_53, ptr %reg_52
	%reg_54 = load i32, ptr %reg_52
	%reg_55 = load i32, ptr %reg_17
	%reg_56 = icmp ne i32 %reg_55, 0
	br i1 %reg_56, label %Block4, label %Block5
Block4:
	%reg_57 = load i32, ptr %reg_17
	%reg_58 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_57
	%reg_59 = load i32, ptr %reg_3
	store i32 %reg_59, ptr %reg_58
	%reg_60 = load i32, ptr %reg_58
	br label %Block5
Block5:
	%reg_61 = load i32, ptr %reg_3
	call void @push_up(i32 %reg_61)
	%reg_62 = load i32, ptr %reg_2
	call void @push_up(i32 %reg_62)
	ret void
}

define void @splay(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_14 = alloca i32
	%reg_10 = alloca i32
	%reg_4 = alloca i32
	%reg_3 = alloca i32
	store i32 %reg_1, ptr %reg_3
	store i32 %reg_2, ptr %reg_4
	br label %Block1
Block1:
	%reg_5 = load i32, ptr %reg_3
	%reg_6 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_5
	%reg_7 = load i32, ptr %reg_6
	%reg_8 = load i32, ptr %reg_4
	%reg_9 = icmp ne i32 %reg_7, %reg_8
	br i1 %reg_9, label %Block2, label %Block3
Block2:
	%reg_11 = load i32, ptr %reg_3
	%reg_12 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_11
	%reg_13 = load i32, ptr %reg_12
	store i32 %reg_13, ptr %reg_10
	%reg_15 = load i32, ptr %reg_10
	%reg_16 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_15
	%reg_17 = load i32, ptr %reg_16
	store i32 %reg_17, ptr %reg_14
	%reg_18 = load i32, ptr %reg_14
	%reg_19 = load i32, ptr %reg_4
	%reg_20 = icmp eq i32 %reg_18, %reg_19
	br i1 %reg_20, label %Block4, label %Block5
Block3:
	ret void
Block4:
	%reg_21 = load i32, ptr %reg_3
	call void @rotate(i32 %reg_21)
	br label %Block6
Block5:
	%reg_22 = load i32, ptr %reg_3
	%reg_23 = call i32 @son(i32 %reg_22)
	%reg_24 = load i32, ptr %reg_10
	%reg_25 = call i32 @son(i32 %reg_24)
	%reg_26 = call i32 @xor_01(i32 %reg_23, i32 %reg_25)
	%reg_27 = icmp ne i32 %reg_26, 0
	br i1 %reg_27, label %Block7, label %Block8
Block6:
	br label %Block1
Block7:
	%reg_28 = load i32, ptr %reg_3
	call void @rotate(i32 %reg_28)
	%reg_29 = load i32, ptr %reg_3
	call void @rotate(i32 %reg_29)
	br label %Block9
Block8:
	%reg_30 = load i32, ptr %reg_10
	call void @rotate(i32 %reg_30)
	%reg_31 = load i32, ptr %reg_3
	call void @rotate(i32 %reg_31)
	br label %Block9
Block9:
	br label %Block6
}

define i32 @get_kth(i32 %reg_1)
{
Block0:
	%reg_7 = alloca i32
	%reg_2 = alloca i32
	store i32 %reg_1, ptr %reg_2
	%reg_3 = load i32, ptr %reg_2
	%reg_4 = add i32 1, 0
	%reg_5 = sub i32 %reg_3, %reg_4
	store i32 %reg_5, ptr %reg_2
	%reg_6 = load i32, ptr %reg_2
	%reg_8 = load i32, ptr @root
	store i32 %reg_8, ptr %reg_7
	br label %Block1
Block1:
	%reg_9 = load i32, ptr %reg_7
	%reg_10 = icmp ne i32 %reg_9, 0
	br i1 %reg_10, label %Block2, label %Block3
Block2:
	%reg_11 = load i32, ptr %reg_7
	call void @putint(i32 %reg_11)
	%reg_12 = add i32 32, 0
	call void @putch(i32 %reg_12)
	%reg_13 = load i32, ptr %reg_7
	%reg_14 = add i32 0, 0
	%reg_15 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_13, i32 %reg_14
	%reg_16 = load i32, ptr %reg_15
	call void @putint(i32 %reg_16)
	%reg_17 = add i32 32, 0
	call void @putch(i32 %reg_17)
	%reg_18 = load i32, ptr %reg_7
	%reg_19 = add i32 1, 0
	%reg_20 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_18, i32 %reg_19
	%reg_21 = load i32, ptr %reg_20
	call void @putint(i32 %reg_21)
	%reg_22 = add i32 10, 0
	call void @putch(i32 %reg_22)
	%reg_23 = load i32, ptr %reg_7
	%reg_24 = add i32 0, 0
	%reg_25 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_23, i32 %reg_24
	%reg_26 = load i32, ptr %reg_25
	%reg_27 = getelementptr [100005 x i32], ptr @siz, i32 0, i32 %reg_26
	%reg_28 = load i32, ptr %reg_27
	%reg_29 = load i32, ptr %reg_2
	%reg_30 = icmp sgt i32 %reg_28, %reg_29
	br i1 %reg_30, label %Block4, label %Block5
Block3:
	%reg_69 = add i32 0, 0
	ret i32 %reg_69
Block4:
	%reg_31 = load i32, ptr %reg_7
	call void @push_down(i32 %reg_31)
	%reg_32 = load i32, ptr %reg_7
	%reg_33 = add i32 0, 0
	%reg_34 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_32, i32 %reg_33
	%reg_35 = load i32, ptr %reg_34
	store i32 %reg_35, ptr %reg_7
	%reg_36 = load i32, ptr %reg_7
	br label %Block6
Block5:
	%reg_37 = load i32, ptr %reg_7
	%reg_38 = add i32 0, 0
	%reg_39 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_37, i32 %reg_38
	%reg_40 = load i32, ptr %reg_39
	%reg_41 = getelementptr [100005 x i32], ptr @siz, i32 0, i32 %reg_40
	%reg_42 = load i32, ptr %reg_41
	%reg_43 = load i32, ptr %reg_7
	%reg_44 = getelementptr [100005 x i32], ptr @cnt, i32 0, i32 %reg_43
	%reg_45 = load i32, ptr %reg_44
	%reg_46 = add i32 %reg_42, %reg_45
	%reg_47 = load i32, ptr %reg_2
	%reg_48 = icmp sgt i32 %reg_46, %reg_47
	br i1 %reg_48, label %Block7, label %Block8
Block6:
	br label %Block1
Block7:
	%reg_49 = load i32, ptr %reg_7
	ret i32 %reg_49
Block8:
	%reg_50 = load i32, ptr %reg_2
	%reg_51 = load i32, ptr %reg_7
	%reg_52 = add i32 0, 0
	%reg_53 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_51, i32 %reg_52
	%reg_54 = load i32, ptr %reg_53
	%reg_55 = getelementptr [100005 x i32], ptr @siz, i32 0, i32 %reg_54
	%reg_56 = load i32, ptr %reg_55
	%reg_57 = load i32, ptr %reg_7
	%reg_58 = getelementptr [100005 x i32], ptr @cnt, i32 0, i32 %reg_57
	%reg_59 = load i32, ptr %reg_58
	%reg_60 = add i32 %reg_56, %reg_59
	%reg_61 = sub i32 %reg_50, %reg_60
	store i32 %reg_61, ptr %reg_2
	%reg_62 = load i32, ptr %reg_2
	%reg_63 = load i32, ptr %reg_7
	call void @push_down(i32 %reg_63)
	%reg_64 = load i32, ptr %reg_7
	%reg_65 = add i32 1, 0
	%reg_66 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_64, i32 %reg_65
	%reg_67 = load i32, ptr %reg_66
	store i32 %reg_67, ptr %reg_7
	%reg_68 = load i32, ptr %reg_7
	br label %Block9
Block9:
	br label %Block6
}

define void @reverse(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_34 = alloca i32
	%reg_21 = alloca i32
	%reg_8 = alloca i32
	%reg_5 = alloca i32
	%reg_4 = alloca i32
	%reg_3 = alloca i32
	store i32 %reg_1, ptr %reg_3
	store i32 %reg_2, ptr %reg_4
	%reg_6 = load i32, ptr %reg_3
	%reg_7 = call i32 @get_kth(i32 %reg_6)
	store i32 %reg_7, ptr %reg_5
	%reg_9 = load i32, ptr %reg_4
	%reg_10 = add i32 2, 0
	%reg_11 = add i32 %reg_9, %reg_10
	%reg_12 = call i32 @get_kth(i32 %reg_11)
	store i32 %reg_12, ptr %reg_8
	%reg_13 = load i32, ptr %reg_5
	call void @putint(i32 %reg_13)
	%reg_14 = add i32 32, 0
	call void @putch(i32 %reg_14)
	%reg_15 = load i32, ptr %reg_8
	call void @putint(i32 %reg_15)
	%reg_16 = add i32 10, 0
	call void @putch(i32 %reg_16)
	%reg_17 = load i32, ptr %reg_5
	%reg_18 = add i32 0, 0
	call void @splay(i32 %reg_17, i32 %reg_18)
	%reg_19 = load i32, ptr %reg_8
	%reg_20 = load i32, ptr @root
	call void @splay(i32 %reg_19, i32 %reg_20)
	%reg_22 = load i32, ptr %reg_8
	%reg_23 = add i32 0, 0
	%reg_24 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_22, i32 %reg_23
	%reg_25 = load i32, ptr %reg_24
	store i32 %reg_25, ptr %reg_21
	%reg_26 = load i32, ptr %reg_21
	%reg_27 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_26
	%reg_28 = load i32, ptr %reg_21
	%reg_29 = getelementptr [100005 x i32], ptr @tag, i32 0, i32 %reg_28
	%reg_30 = load i32, ptr %reg_29
	%reg_31 = add i32 1, 0
	%reg_32 = call i32 @xor_01(i32 %reg_30, i32 %reg_31)
	store i32 %reg_32, ptr %reg_27
	%reg_33 = load i32, ptr %reg_27
	%reg_35 = load i32, ptr %reg_21
	%reg_36 = add i32 0, 0
	%reg_37 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_35, i32 %reg_36
	%reg_38 = load i32, ptr %reg_37
	store i32 %reg_38, ptr %reg_34
	%reg_39 = load i32, ptr %reg_21
	%reg_40 = add i32 0, 0
	%reg_41 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_39, i32 %reg_40
	%reg_42 = load i32, ptr %reg_21
	%reg_43 = add i32 1, 0
	%reg_44 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_42, i32 %reg_43
	%reg_45 = load i32, ptr %reg_44
	store i32 %reg_45, ptr %reg_41
	%reg_46 = load i32, ptr %reg_41
	%reg_47 = load i32, ptr %reg_21
	%reg_48 = add i32 1, 0
	%reg_49 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_47, i32 %reg_48
	%reg_50 = load i32, ptr %reg_34
	store i32 %reg_50, ptr %reg_49
	%reg_51 = load i32, ptr %reg_49
	ret void
}

define i32 @build(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_68 = alloca i32
	%reg_53 = alloca i32
	%reg_15 = alloca i32
	%reg_9 = alloca i32
	%reg_4 = alloca i32
	%reg_3 = alloca i32
	store i32 %reg_1, ptr %reg_3
	store i32 %reg_2, ptr %reg_4
	%reg_5 = load i32, ptr %reg_3
	%reg_6 = load i32, ptr %reg_4
	%reg_7 = icmp sgt i32 %reg_5, %reg_6
	br i1 %reg_7, label %Block1, label %Block2
Block1:
	%reg_8 = add i32 0, 0
	ret i32 %reg_8
Block2:
	%reg_10 = load i32, ptr %reg_3
	%reg_11 = load i32, ptr %reg_4
	%reg_12 = add i32 %reg_10, %reg_11
	%reg_13 = add i32 2, 0
	%reg_14 = sdiv i32 %reg_12, %reg_13
	store i32 %reg_14, ptr %reg_9
	%reg_16 = load i32, ptr %reg_9
	%reg_17 = getelementptr [100005 x i32], ptr @a, i32 0, i32 %reg_16
	%reg_18 = load i32, ptr %reg_17
	store i32 %reg_18, ptr %reg_15
	%reg_19 = load i32, ptr %reg_15
	%reg_20 = load i32, ptr @inf
	%reg_21 = sub i32 0, %reg_20
	%reg_22 = icmp eq i32 %reg_19, %reg_21
	br i1 %reg_22, label %Block6, label %Block5
Block3:
	%reg_27 = load i32, ptr @tot
	%reg_28 = add i32 1, 0
	%reg_29 = add i32 %reg_27, %reg_28
	store i32 %reg_29, ptr %reg_15
	%reg_30 = load i32, ptr %reg_15
	%reg_31 = load i32, ptr @tot
	%reg_32 = add i32 1, 0
	%reg_33 = add i32 %reg_31, %reg_32
	store i32 %reg_33, ptr @tot
	%reg_34 = load i32, ptr @tot
	br label %Block4
Block4:
	%reg_35 = load i32, ptr %reg_15
	%reg_36 = getelementptr [100005 x i32], ptr @data, i32 0, i32 %reg_35
	%reg_37 = load i32, ptr %reg_9
	%reg_38 = getelementptr [100005 x i32], ptr @a, i32 0, i32 %reg_37
	%reg_39 = load i32, ptr %reg_38
	store i32 %reg_39, ptr %reg_36
	%reg_40 = load i32, ptr %reg_36
	%reg_41 = load i32, ptr %reg_15
	%reg_42 = getelementptr [100005 x i32], ptr @cnt, i32 0, i32 %reg_41
	%reg_43 = add i32 1, 0
	store i32 %reg_43, ptr %reg_42
	%reg_44 = load i32, ptr %reg_42
	%reg_45 = load i32, ptr %reg_15
	%reg_46 = getelementptr [100005 x i32], ptr @siz, i32 0, i32 %reg_45
	%reg_47 = add i32 1, 0
	store i32 %reg_47, ptr %reg_46
	%reg_48 = load i32, ptr %reg_46
	%reg_49 = load i32, ptr %reg_3
	%reg_50 = load i32, ptr %reg_4
	%reg_51 = icmp eq i32 %reg_49, %reg_50
	br i1 %reg_51, label %Block7, label %Block8
Block5:
	%reg_23 = load i32, ptr %reg_15
	%reg_24 = load i32, ptr @inf
	%reg_25 = icmp eq i32 %reg_23, %reg_24
	br label %Block6
Block6:
	%reg_26 = phi i1 [ %reg_22, %Block2 ], [ %reg_25, %Block5 ]
	br i1 %reg_26, label %Block3, label %Block4
Block7:
	%reg_52 = load i32, ptr %reg_15
	ret i32 %reg_52
Block8:
	%reg_54 = load i32, ptr %reg_3
	%reg_55 = load i32, ptr %reg_9
	%reg_56 = add i32 1, 0
	%reg_57 = sub i32 %reg_55, %reg_56
	%reg_58 = call i32 @build(i32 %reg_54, i32 %reg_57)
	store i32 %reg_58, ptr %reg_53
	%reg_59 = load i32, ptr %reg_15
	%reg_60 = add i32 0, 0
	%reg_61 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_59, i32 %reg_60
	%reg_62 = load i32, ptr %reg_53
	store i32 %reg_62, ptr %reg_61
	%reg_63 = load i32, ptr %reg_61
	%reg_64 = load i32, ptr %reg_53
	%reg_65 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_64
	%reg_66 = load i32, ptr %reg_15
	store i32 %reg_66, ptr %reg_65
	%reg_67 = load i32, ptr %reg_65
	%reg_69 = load i32, ptr %reg_9
	%reg_70 = add i32 1, 0
	%reg_71 = add i32 %reg_69, %reg_70
	%reg_72 = load i32, ptr %reg_4
	%reg_73 = call i32 @build(i32 %reg_71, i32 %reg_72)
	store i32 %reg_73, ptr %reg_68
	%reg_74 = load i32, ptr %reg_15
	%reg_75 = add i32 1, 0
	%reg_76 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_74, i32 %reg_75
	%reg_77 = load i32, ptr %reg_68
	store i32 %reg_77, ptr %reg_76
	%reg_78 = load i32, ptr %reg_76
	%reg_79 = load i32, ptr %reg_68
	%reg_80 = getelementptr [100005 x i32], ptr @fa, i32 0, i32 %reg_79
	%reg_81 = load i32, ptr %reg_15
	store i32 %reg_81, ptr %reg_80
	%reg_82 = load i32, ptr %reg_80
	%reg_83 = load i32, ptr %reg_15
	call void @push_up(i32 %reg_83)
	%reg_84 = load i32, ptr %reg_3
	call void @putint(i32 %reg_84)
	%reg_85 = add i32 32, 0
	call void @putch(i32 %reg_85)
	%reg_86 = load i32, ptr %reg_4
	call void @putint(i32 %reg_86)
	%reg_87 = add i32 32, 0
	call void @putch(i32 %reg_87)
	%reg_88 = load i32, ptr %reg_15
	call void @putint(i32 %reg_88)
	%reg_89 = add i32 32, 0
	call void @putch(i32 %reg_89)
	%reg_90 = load i32, ptr %reg_15
	%reg_91 = add i32 0, 0
	%reg_92 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_90, i32 %reg_91
	%reg_93 = load i32, ptr %reg_92
	call void @putint(i32 %reg_93)
	%reg_94 = add i32 32, 0
	call void @putch(i32 %reg_94)
	%reg_95 = load i32, ptr %reg_15
	%reg_96 = add i32 1, 0
	%reg_97 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_95, i32 %reg_96
	%reg_98 = load i32, ptr %reg_97
	call void @putint(i32 %reg_98)
	%reg_99 = add i32 10, 0
	call void @putch(i32 %reg_99)
	%reg_100 = load i32, ptr %reg_15
	ret i32 %reg_100
}

define void @get_ans(i32 %reg_1)
{
Block0:
	%reg_2 = alloca i32
	store i32 %reg_1, ptr %reg_2
	%reg_3 = load i32, ptr %reg_2
	call void @push_down(i32 %reg_3)
	%reg_4 = load i32, ptr %reg_2
	%reg_5 = add i32 0, 0
	%reg_6 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_4, i32 %reg_5
	%reg_7 = load i32, ptr %reg_6
	%reg_8 = icmp ne i32 %reg_7, 0
	br i1 %reg_8, label %Block1, label %Block2
Block1:
	%reg_9 = load i32, ptr %reg_2
	%reg_10 = add i32 0, 0
	%reg_11 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_9, i32 %reg_10
	%reg_12 = load i32, ptr %reg_11
	call void @get_ans(i32 %reg_12)
	br label %Block2
Block2:
	%reg_13 = load i32, ptr %reg_2
	%reg_14 = getelementptr [100005 x i32], ptr @data, i32 0, i32 %reg_13
	%reg_15 = load i32, ptr %reg_14
	%reg_16 = load i32, ptr @inf
	%reg_17 = sub i32 0, %reg_16
	%reg_18 = icmp ne i32 %reg_15, %reg_17
	br i1 %reg_18, label %Block5, label %Block6
Block3:
	%reg_25 = load i32, ptr %reg_2
	%reg_26 = getelementptr [100005 x i32], ptr @data, i32 0, i32 %reg_25
	%reg_27 = load i32, ptr %reg_26
	call void @putint(i32 %reg_27)
	%reg_28 = add i32 32, 0
	call void @putch(i32 %reg_28)
	br label %Block4
Block4:
	%reg_29 = load i32, ptr %reg_2
	%reg_30 = add i32 1, 0
	%reg_31 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_29, i32 %reg_30
	%reg_32 = load i32, ptr %reg_31
	%reg_33 = icmp ne i32 %reg_32, 0
	br i1 %reg_33, label %Block7, label %Block8
Block5:
	%reg_19 = load i32, ptr %reg_2
	%reg_20 = getelementptr [100005 x i32], ptr @data, i32 0, i32 %reg_19
	%reg_21 = load i32, ptr %reg_20
	%reg_22 = load i32, ptr @inf
	%reg_23 = icmp ne i32 %reg_21, %reg_22
	br label %Block6
Block6:
	%reg_24 = phi i1 [ 0, %Block2 ], [ %reg_23, %Block5 ]
	br i1 %reg_24, label %Block3, label %Block4
Block7:
	%reg_34 = load i32, ptr %reg_2
	%reg_35 = add i32 1, 0
	%reg_36 = getelementptr [100005 x [2 x i32]], ptr @ch, i32 0, i32 %reg_34, i32 %reg_35
	%reg_37 = load i32, ptr %reg_36
	call void @get_ans(i32 %reg_37)
	br label %Block8
Block8:
	ret void
}

define i32 @main()
{
Block0:
	%reg_48 = alloca i32
	%reg_46 = alloca i32
	%reg_16 = alloca i32
	%reg_3 = alloca i32
	%reg_1 = alloca i32
	%reg_2 = call i32 @getint()
	store i32 %reg_2, ptr %reg_1
	%reg_4 = call i32 @getint()
	store i32 %reg_4, ptr %reg_3
	%reg_5 = add i32 1, 0
	%reg_6 = getelementptr [100005 x i32], ptr @a, i32 0, i32 %reg_5
	%reg_7 = load i32, ptr @inf
	%reg_8 = sub i32 0, %reg_7
	store i32 %reg_8, ptr %reg_6
	%reg_9 = load i32, ptr %reg_6
	%reg_10 = load i32, ptr %reg_1
	%reg_11 = add i32 2, 0
	%reg_12 = add i32 %reg_10, %reg_11
	%reg_13 = getelementptr [100005 x i32], ptr @a, i32 0, i32 %reg_12
	%reg_14 = load i32, ptr @inf
	store i32 %reg_14, ptr %reg_13
	%reg_15 = load i32, ptr %reg_13
	%reg_17 = add i32 2, 0
	store i32 %reg_17, ptr %reg_16
	br label %Block1
Block1:
	%reg_18 = load i32, ptr %reg_16
	%reg_19 = load i32, ptr %reg_1
	%reg_20 = add i32 1, 0
	%reg_21 = add i32 %reg_19, %reg_20
	%reg_22 = icmp sle i32 %reg_18, %reg_21
	br i1 %reg_22, label %Block2, label %Block3
Block2:
	%reg_23 = load i32, ptr %reg_16
	%reg_24 = getelementptr [100005 x i32], ptr @a, i32 0, i32 %reg_23
	%reg_25 = load i32, ptr %reg_16
	%reg_26 = add i32 1, 0
	%reg_27 = sub i32 %reg_25, %reg_26
	store i32 %reg_27, ptr %reg_24
	%reg_28 = load i32, ptr %reg_24
	%reg_29 = load i32, ptr %reg_16
	%reg_30 = add i32 1, 0
	%reg_31 = add i32 %reg_29, %reg_30
	store i32 %reg_31, ptr %reg_16
	%reg_32 = load i32, ptr %reg_16
	br label %Block1
Block3:
	%reg_33 = load i32, ptr %reg_1
	store i32 %reg_33, ptr @tot
	%reg_34 = load i32, ptr @tot
	%reg_35 = add i32 1, 0
	%reg_36 = load i32, ptr %reg_1
	%reg_37 = add i32 2, 0
	%reg_38 = add i32 %reg_36, %reg_37
	%reg_39 = call i32 @build(i32 %reg_35, i32 %reg_38)
	store i32 %reg_39, ptr @root
	%reg_40 = load i32, ptr @root
	%reg_41 = add i32 1, 0
	store i32 %reg_41, ptr %reg_16
	%reg_42 = load i32, ptr %reg_16
	br label %Block4
Block4:
	%reg_43 = load i32, ptr %reg_16
	%reg_44 = load i32, ptr %reg_3
	%reg_45 = icmp sle i32 %reg_43, %reg_44
	br i1 %reg_45, label %Block5, label %Block6
Block5:
	%reg_47 = call i32 @getint()
	store i32 %reg_47, ptr %reg_46
	%reg_49 = call i32 @getint()
	store i32 %reg_49, ptr %reg_48
	%reg_50 = load i32, ptr %reg_46
	%reg_51 = load i32, ptr %reg_48
	call void @reverse(i32 %reg_50, i32 %reg_51)
	%reg_52 = load i32, ptr %reg_16
	%reg_53 = add i32 1, 0
	%reg_54 = add i32 %reg_52, %reg_53
	store i32 %reg_54, ptr %reg_16
	%reg_55 = load i32, ptr %reg_16
	br label %Block4
Block6:
	%reg_56 = load i32, ptr @root
	call void @get_ans(i32 %reg_56)
	%reg_57 = add i32 10, 0
	call void @putch(i32 %reg_57)
	%reg_58 = add i32 0, 0
	ret i32 %reg_58
}
