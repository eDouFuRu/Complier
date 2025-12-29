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
@g = global i32 63

; Function Definitions
define i32 @add(i32 %reg_1, i32 %reg_2)
{
Block0:
	%reg_7 = add i32 %reg_1, %reg_2
	ret i32 %reg_7
}

define i32 @sadd(i32 %reg_1, i32 %reg_2)
{
Block0:
	store i32 80, ptr @g
	%reg_9 = add i32 %reg_1, %reg_2
	ret i32 %reg_9
}

define i32 @main()
{
Block0:
	%reg_2 = call i32 @getint()
	%reg_4 = call i32 @getint()
	br label %Block1
Block1:
	%reg_1726 = phi i32 [ %reg_66, %Block5 ], [ 0, %Block0 ]
	%reg_1727 = phi i32 [ %reg_1691, %Block5 ], [ 0, %Block0 ]
	%reg_51 = icmp slt i32 %reg_1727, %reg_4
	br i1 %reg_51, label %Block2, label %Block3
Block2:
	%reg_54 = add i32 %reg_1726, %reg_1727
	%reg_57 = sdiv i32 %reg_1727, 4
	%reg_58 = add i32 %reg_54, %reg_57
	%reg_61 = sdiv i32 %reg_1727, 10
	%reg_62 = add i32 %reg_58, %reg_61
	%reg_66 = srem i32 %reg_62, 998244353
	%reg_1510 = srem i32 %reg_1727, 2
	%reg_1512 = icmp eq i32 %reg_1510, 0
	br i1 %reg_1512, label %Block4, label %Block5
Block3:
	call void @putint(i32 %reg_1726)
	call void @putch(i32 10)
	store i32 80, ptr @g
	%reg_1723 = load i32, ptr @g
	call void @putch(i32 %reg_1723)
	call void @putch(i32 10)
	ret i32 0
Block4:
	br label %Block5
Block5:
	%reg_1691 = add i32 %reg_1727, 1
	br label %Block1
}
