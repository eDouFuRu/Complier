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
@loopCount = global i32 0

; Function Definitions
define i32 @func(i32 %reg_1, i32 %reg_2, i32 %reg_3, i32 %reg_4, i32 %reg_5, i32 %reg_6, i32 %reg_7, i32 %reg_8, i32 %reg_9, i32 %reg_10, i32 %reg_11, i32 %reg_12, i32 %reg_13, i32 %reg_14, i32 %reg_15)
{
Block0:
	%reg_43 = add i32 %reg_1, %reg_2
	%reg_45 = add i32 %reg_43, %reg_3
	%reg_47 = add i32 %reg_45, %reg_4
	%reg_49 = add i32 %reg_47, %reg_5
	%reg_51 = add i32 %reg_49, %reg_6
	%reg_53 = add i32 %reg_51, %reg_7
	%reg_55 = add i32 %reg_53, %reg_8
	%reg_57 = add i32 %reg_55, %reg_9
	%reg_59 = add i32 %reg_57, %reg_10
	%reg_61 = add i32 %reg_59, %reg_11
	%reg_63 = add i32 %reg_61, %reg_12
	%reg_65 = add i32 %reg_63, %reg_13
	%reg_67 = add i32 %reg_65, %reg_14
	%reg_69 = add i32 %reg_67, %reg_15
	%reg_70 = add i32 0, %reg_69
	%reg_102 = add i32 %reg_70, %reg_69
	%reg_134 = add i32 %reg_102, %reg_69
	%reg_166 = add i32 %reg_134, %reg_69
	%reg_198 = add i32 %reg_166, %reg_69
	%reg_230 = add i32 %reg_198, %reg_69
	%reg_262 = add i32 %reg_230, %reg_69
	%reg_294 = add i32 %reg_262, %reg_69
	%reg_327 = mul i32 %reg_69, 0
	%reg_328 = icmp eq i32 %reg_294, %reg_327
	%reg_614 = add i32 %reg_1, %reg_2
	%reg_616 = add i32 %reg_614, %reg_3
	%reg_618 = add i32 %reg_616, %reg_4
	%reg_620 = add i32 %reg_618, %reg_5
	%reg_622 = add i32 %reg_620, %reg_6
	%reg_624 = add i32 %reg_622, %reg_7
	%reg_626 = add i32 %reg_624, %reg_8
	%reg_628 = add i32 %reg_626, %reg_9
	%reg_630 = add i32 %reg_628, %reg_10
	%reg_632 = add i32 %reg_630, %reg_11
	%reg_634 = add i32 %reg_632, %reg_12
	%reg_636 = add i32 %reg_634, %reg_13
	%reg_638 = add i32 %reg_636, %reg_14
	%reg_640 = add i32 %reg_638, %reg_15
	%reg_3488 = icmp ne i32 %reg_640, 0
	br label %Block1
Block1:
	%reg_3525 = phi i32 [ 0, %Block0 ], [ %reg_3511, %Block32 ]
	%reg_3526 = phi i32 [ 0, %Block0 ], [ %reg_3507, %Block32 ]
	%reg_36 = load i32, ptr @loopCount
	%reg_37 = icmp slt i32 %reg_3525, %reg_36
	br i1 %reg_37, label %Block2, label %Block3
Block2:
	br i1 %reg_328, label %Block4, label %Block5
Block3:
	ret i32 %reg_3526
Block4:
	br label %Block6
Block5:
	%reg_334 = add i32 %reg_1, %reg_2
	%reg_336 = add i32 %reg_334, %reg_3
	%reg_338 = add i32 %reg_336, %reg_4
	%reg_340 = add i32 %reg_338, %reg_5
	%reg_342 = add i32 %reg_340, %reg_6
	%reg_344 = add i32 %reg_342, %reg_7
	%reg_346 = add i32 %reg_344, %reg_8
	%reg_348 = add i32 %reg_346, %reg_9
	%reg_350 = add i32 %reg_348, %reg_10
	%reg_352 = add i32 %reg_350, %reg_11
	%reg_354 = add i32 %reg_352, %reg_12
	%reg_356 = add i32 %reg_354, %reg_13
	%reg_358 = add i32 %reg_356, %reg_14
	%reg_360 = add i32 %reg_358, %reg_15
	%reg_362 = mul i32 %reg_360, 1
	%reg_363 = icmp eq i32 %reg_294, %reg_362
	br i1 %reg_363, label %Block7, label %Block8
Block6:
	%reg_3523 = phi i32 [ 0, %Block4 ], [ %reg_3522, %Block9 ]
	%reg_641 = mul i32 %reg_3523, %reg_640
	%reg_673 = add i32 %reg_641, %reg_640
	%reg_705 = add i32 %reg_673, %reg_640
	%reg_737 = add i32 %reg_705, %reg_640
	%reg_769 = add i32 %reg_737, %reg_640
	%reg_801 = add i32 %reg_769, %reg_640
	%reg_833 = add i32 %reg_801, %reg_640
	%reg_865 = add i32 %reg_833, %reg_640
	%reg_897 = add i32 %reg_865, %reg_640
	%reg_929 = add i32 %reg_897, %reg_640
	%reg_961 = add i32 %reg_929, %reg_640
	%reg_993 = add i32 %reg_961, %reg_640
	%reg_1025 = add i32 %reg_993, %reg_640
	%reg_1057 = add i32 %reg_1025, %reg_640
	%reg_1089 = add i32 %reg_1057, %reg_640
	%reg_1121 = add i32 %reg_1089, %reg_640
	%reg_1153 = add i32 %reg_1121, %reg_640
	%reg_1185 = add i32 %reg_1153, %reg_640
	%reg_1217 = add i32 %reg_1185, %reg_640
	%reg_1249 = add i32 %reg_1217, %reg_640
	%reg_1281 = add i32 %reg_1249, %reg_640
	%reg_1313 = add i32 %reg_1281, %reg_640
	%reg_1345 = add i32 %reg_1313, %reg_640
	%reg_1377 = add i32 %reg_1345, %reg_640
	%reg_1409 = add i32 %reg_1377, %reg_640
	%reg_1441 = add i32 %reg_1409, %reg_640
	%reg_1473 = add i32 %reg_1441, %reg_640
	%reg_1505 = add i32 %reg_1473, %reg_640
	%reg_1537 = add i32 %reg_1505, %reg_640
	%reg_1569 = add i32 %reg_1537, %reg_640
	%reg_1601 = add i32 %reg_1569, %reg_640
	%reg_1633 = add i32 %reg_1601, %reg_640
	%reg_1665 = add i32 %reg_1633, %reg_640
	%reg_1697 = add i32 %reg_1665, %reg_640
	%reg_1729 = add i32 %reg_1697, %reg_640
	%reg_1761 = add i32 %reg_1729, %reg_640
	%reg_1793 = add i32 %reg_1761, %reg_640
	%reg_1825 = add i32 %reg_1793, %reg_640
	%reg_1857 = add i32 %reg_1825, %reg_640
	%reg_1889 = add i32 %reg_1857, %reg_640
	%reg_1921 = add i32 %reg_1889, %reg_640
	%reg_1953 = add i32 %reg_1921, %reg_640
	%reg_1985 = add i32 %reg_1953, %reg_640
	%reg_2017 = add i32 %reg_1985, %reg_640
	%reg_2049 = add i32 %reg_2017, %reg_640
	%reg_2081 = add i32 %reg_2049, %reg_640
	%reg_2113 = add i32 %reg_2081, %reg_640
	%reg_2145 = add i32 %reg_2113, %reg_640
	%reg_2177 = add i32 %reg_2145, %reg_640
	%reg_2209 = add i32 %reg_2177, %reg_640
	%reg_2241 = add i32 %reg_2209, %reg_640
	%reg_2273 = add i32 %reg_2241, %reg_640
	%reg_2305 = add i32 %reg_2273, %reg_640
	%reg_2337 = add i32 %reg_2305, %reg_640
	%reg_2369 = add i32 %reg_2337, %reg_640
	%reg_2401 = add i32 %reg_2369, %reg_640
	%reg_2433 = add i32 %reg_2401, %reg_640
	%reg_2465 = add i32 %reg_2433, %reg_640
	%reg_2497 = add i32 %reg_2465, %reg_640
	%reg_2529 = add i32 %reg_2497, %reg_640
	%reg_2561 = add i32 %reg_2529, %reg_640
	%reg_2593 = add i32 %reg_2561, %reg_640
	%reg_2625 = add i32 %reg_2593, %reg_640
	%reg_2657 = add i32 %reg_2625, %reg_640
	%reg_2689 = add i32 %reg_2657, %reg_640
	%reg_2721 = add i32 %reg_2689, %reg_640
	%reg_2753 = add i32 %reg_2721, %reg_640
	%reg_2785 = add i32 %reg_2753, %reg_640
	%reg_2817 = add i32 %reg_2785, %reg_640
	%reg_2849 = add i32 %reg_2817, %reg_640
	%reg_2881 = add i32 %reg_2849, %reg_640
	%reg_2913 = add i32 %reg_2881, %reg_640
	%reg_2945 = add i32 %reg_2913, %reg_640
	%reg_2977 = add i32 %reg_2945, %reg_640
	%reg_3009 = add i32 %reg_2977, %reg_640
	%reg_3041 = add i32 %reg_3009, %reg_640
	%reg_3073 = add i32 %reg_3041, %reg_640
	%reg_3105 = add i32 %reg_3073, %reg_640
	%reg_3137 = add i32 %reg_3105, %reg_640
	%reg_3169 = add i32 %reg_3137, %reg_640
	%reg_3201 = add i32 %reg_3169, %reg_640
	%reg_3233 = add i32 %reg_3201, %reg_640
	%reg_3265 = add i32 %reg_3233, %reg_640
	%reg_3297 = add i32 %reg_3265, %reg_640
	%reg_3329 = add i32 %reg_3297, %reg_640
	%reg_3361 = add i32 %reg_3329, %reg_640
	%reg_3393 = add i32 %reg_3361, %reg_640
	%reg_3425 = add i32 %reg_3393, %reg_640
	%reg_3457 = add i32 %reg_3425, %reg_640
	br i1 %reg_3488, label %Block30, label %Block31
Block7:
	br label %Block9
Block8:
	%reg_369 = add i32 %reg_1, %reg_2
	%reg_371 = add i32 %reg_369, %reg_3
	%reg_373 = add i32 %reg_371, %reg_4
	%reg_375 = add i32 %reg_373, %reg_5
	%reg_377 = add i32 %reg_375, %reg_6
	%reg_379 = add i32 %reg_377, %reg_7
	%reg_381 = add i32 %reg_379, %reg_8
	%reg_383 = add i32 %reg_381, %reg_9
	%reg_385 = add i32 %reg_383, %reg_10
	%reg_387 = add i32 %reg_385, %reg_11
	%reg_389 = add i32 %reg_387, %reg_12
	%reg_391 = add i32 %reg_389, %reg_13
	%reg_393 = add i32 %reg_391, %reg_14
	%reg_395 = add i32 %reg_393, %reg_15
	%reg_397 = mul i32 %reg_395, 2
	%reg_398 = icmp eq i32 %reg_294, %reg_397
	br i1 %reg_398, label %Block10, label %Block11
Block9:
	%reg_3522 = phi i32 [ 1, %Block7 ], [ %reg_3521, %Block12 ]
	br label %Block6
Block10:
	br label %Block12
Block11:
	%reg_404 = add i32 %reg_1, %reg_2
	%reg_406 = add i32 %reg_404, %reg_3
	%reg_408 = add i32 %reg_406, %reg_4
	%reg_410 = add i32 %reg_408, %reg_5
	%reg_412 = add i32 %reg_410, %reg_6
	%reg_414 = add i32 %reg_412, %reg_7
	%reg_416 = add i32 %reg_414, %reg_8
	%reg_418 = add i32 %reg_416, %reg_9
	%reg_420 = add i32 %reg_418, %reg_10
	%reg_422 = add i32 %reg_420, %reg_11
	%reg_424 = add i32 %reg_422, %reg_12
	%reg_426 = add i32 %reg_424, %reg_13
	%reg_428 = add i32 %reg_426, %reg_14
	%reg_430 = add i32 %reg_428, %reg_15
	%reg_432 = mul i32 %reg_430, 3
	%reg_433 = icmp eq i32 %reg_294, %reg_432
	br i1 %reg_433, label %Block13, label %Block14
Block12:
	%reg_3521 = phi i32 [ 2, %Block10 ], [ %reg_3520, %Block15 ]
	br label %Block9
Block13:
	br label %Block15
Block14:
	%reg_439 = add i32 %reg_1, %reg_2
	%reg_441 = add i32 %reg_439, %reg_3
	%reg_443 = add i32 %reg_441, %reg_4
	%reg_445 = add i32 %reg_443, %reg_5
	%reg_447 = add i32 %reg_445, %reg_6
	%reg_449 = add i32 %reg_447, %reg_7
	%reg_451 = add i32 %reg_449, %reg_8
	%reg_453 = add i32 %reg_451, %reg_9
	%reg_455 = add i32 %reg_453, %reg_10
	%reg_457 = add i32 %reg_455, %reg_11
	%reg_459 = add i32 %reg_457, %reg_12
	%reg_461 = add i32 %reg_459, %reg_13
	%reg_463 = add i32 %reg_461, %reg_14
	%reg_465 = add i32 %reg_463, %reg_15
	%reg_467 = mul i32 %reg_465, 4
	%reg_468 = icmp eq i32 %reg_294, %reg_467
	br i1 %reg_468, label %Block16, label %Block17
Block15:
	%reg_3520 = phi i32 [ 3, %Block13 ], [ %reg_3519, %Block18 ]
	br label %Block12
Block16:
	br label %Block18
Block17:
	%reg_474 = add i32 %reg_1, %reg_2
	%reg_476 = add i32 %reg_474, %reg_3
	%reg_478 = add i32 %reg_476, %reg_4
	%reg_480 = add i32 %reg_478, %reg_5
	%reg_482 = add i32 %reg_480, %reg_6
	%reg_484 = add i32 %reg_482, %reg_7
	%reg_486 = add i32 %reg_484, %reg_8
	%reg_488 = add i32 %reg_486, %reg_9
	%reg_490 = add i32 %reg_488, %reg_10
	%reg_492 = add i32 %reg_490, %reg_11
	%reg_494 = add i32 %reg_492, %reg_12
	%reg_496 = add i32 %reg_494, %reg_13
	%reg_498 = add i32 %reg_496, %reg_14
	%reg_500 = add i32 %reg_498, %reg_15
	%reg_502 = mul i32 %reg_500, 5
	%reg_503 = icmp eq i32 %reg_294, %reg_502
	br i1 %reg_503, label %Block19, label %Block20
Block18:
	%reg_3519 = phi i32 [ 4, %Block16 ], [ %reg_3518, %Block21 ]
	br label %Block15
Block19:
	br label %Block21
Block20:
	%reg_509 = add i32 %reg_1, %reg_2
	%reg_511 = add i32 %reg_509, %reg_3
	%reg_513 = add i32 %reg_511, %reg_4
	%reg_515 = add i32 %reg_513, %reg_5
	%reg_517 = add i32 %reg_515, %reg_6
	%reg_519 = add i32 %reg_517, %reg_7
	%reg_521 = add i32 %reg_519, %reg_8
	%reg_523 = add i32 %reg_521, %reg_9
	%reg_525 = add i32 %reg_523, %reg_10
	%reg_527 = add i32 %reg_525, %reg_11
	%reg_529 = add i32 %reg_527, %reg_12
	%reg_531 = add i32 %reg_529, %reg_13
	%reg_533 = add i32 %reg_531, %reg_14
	%reg_535 = add i32 %reg_533, %reg_15
	%reg_537 = mul i32 %reg_535, 6
	%reg_538 = icmp eq i32 %reg_294, %reg_537
	br i1 %reg_538, label %Block22, label %Block23
Block21:
	%reg_3518 = phi i32 [ 5, %Block19 ], [ %reg_3517, %Block24 ]
	br label %Block18
Block22:
	br label %Block24
Block23:
	%reg_544 = add i32 %reg_1, %reg_2
	%reg_546 = add i32 %reg_544, %reg_3
	%reg_548 = add i32 %reg_546, %reg_4
	%reg_550 = add i32 %reg_548, %reg_5
	%reg_552 = add i32 %reg_550, %reg_6
	%reg_554 = add i32 %reg_552, %reg_7
	%reg_556 = add i32 %reg_554, %reg_8
	%reg_558 = add i32 %reg_556, %reg_9
	%reg_560 = add i32 %reg_558, %reg_10
	%reg_562 = add i32 %reg_560, %reg_11
	%reg_564 = add i32 %reg_562, %reg_12
	%reg_566 = add i32 %reg_564, %reg_13
	%reg_568 = add i32 %reg_566, %reg_14
	%reg_570 = add i32 %reg_568, %reg_15
	%reg_572 = mul i32 %reg_570, 7
	%reg_573 = icmp eq i32 %reg_294, %reg_572
	br i1 %reg_573, label %Block25, label %Block26
Block24:
	%reg_3517 = phi i32 [ 6, %Block22 ], [ %reg_3516, %Block27 ]
	br label %Block21
Block25:
	br label %Block27
Block26:
	%reg_579 = add i32 %reg_1, %reg_2
	%reg_581 = add i32 %reg_579, %reg_3
	%reg_583 = add i32 %reg_581, %reg_4
	%reg_585 = add i32 %reg_583, %reg_5
	%reg_587 = add i32 %reg_585, %reg_6
	%reg_589 = add i32 %reg_587, %reg_7
	%reg_591 = add i32 %reg_589, %reg_8
	%reg_593 = add i32 %reg_591, %reg_9
	%reg_595 = add i32 %reg_593, %reg_10
	%reg_597 = add i32 %reg_595, %reg_11
	%reg_599 = add i32 %reg_597, %reg_12
	%reg_601 = add i32 %reg_599, %reg_13
	%reg_603 = add i32 %reg_601, %reg_14
	%reg_605 = add i32 %reg_603, %reg_15
	%reg_607 = mul i32 %reg_605, 8
	%reg_608 = icmp eq i32 %reg_294, %reg_607
	br i1 %reg_608, label %Block28, label %Block29
Block27:
	%reg_3516 = phi i32 [ 7, %Block25 ], [ %reg_3524, %Block29 ]
	br label %Block24
Block28:
	br label %Block29
Block29:
	%reg_3524 = phi i32 [ %reg_294, %Block26 ], [ 8, %Block28 ]
	br label %Block27
Block30:
	%reg_3491 = mul i32 %reg_3457, 1
	br label %Block32
Block31:
	%reg_3495 = mul i32 %reg_3457, 0
	br label %Block32
Block32:
	%reg_3514 = phi i32 [ %reg_3495, %Block31 ], [ %reg_3491, %Block30 ]
	%reg_3499 = sdiv i32 %reg_3514, 100
	%reg_3503 = add i32 %reg_3526, %reg_3499
	%reg_3507 = srem i32 %reg_3503, 1500000001
	%reg_3511 = add i32 %reg_3525, 1
	br label %Block1
}

define i32 @main()
{
Block0:
	%reg_1 = call i32 @getint()
	store i32 %reg_1, ptr @loopCount
	%reg_4 = call i32 @getint()
	%reg_6 = call i32 @getint()
	%reg_8 = call i32 @getint()
	%reg_12 = call i32 @getint()
	%reg_21 = add i32 %reg_4, %reg_6
	%reg_25 = add i32 %reg_6, %reg_8
	%reg_30 = mul i32 3, %reg_6
	%reg_31 = sub i32 %reg_21, %reg_30
	%reg_34 = mul i32 2, %reg_6
	%reg_35 = add i32 %reg_31, %reg_34
	%reg_39 = add i32 %reg_25, %reg_35
	br label %Block1
Block1:
	%reg_94 = phi i32 [ %reg_42, %Block2 ], [ 10, %Block0 ]
	%reg_96 = phi i32 [ %reg_46, %Block2 ], [ 0, %Block0 ]
	%reg_17 = icmp slt i32 %reg_96, %reg_12
	br i1 %reg_17, label %Block2, label %Block3
Block2:
	%reg_42 = add i32 %reg_94, %reg_39
	%reg_46 = add i32 %reg_96, 1
	br label %Block1
Block3:
	%reg_54 = add i32 %reg_4, %reg_6
	%reg_57 = add i32 %reg_4, %reg_8
	%reg_60 = add i32 %reg_6, %reg_8
	%reg_65 = add i32 %reg_54, %reg_8
	%reg_72 = mul i32 2, %reg_6
	%reg_75 = sdiv i32 %reg_8, 3
	%reg_79 = mul i32 3, %reg_6
	%reg_80 = add i32 %reg_4, %reg_79
	%reg_83 = mul i32 %reg_8, 2
	%reg_84 = call i32 @func(i32 %reg_4, i32 %reg_6, i32 %reg_8, i32 %reg_54, i32 %reg_57, i32 %reg_60, i32 %reg_65, i32 %reg_4, i32 %reg_6, i32 %reg_8, i32 %reg_4, i32 %reg_72, i32 %reg_75, i32 %reg_80, i32 %reg_83)
	call void @putint(i32 %reg_84)
	%reg_88 = icmp ne i32 %reg_94, 10
	br i1 %reg_88, label %Block4, label %Block5
Block4:
	call void @putch(i32 63)
	br label %Block5
Block5:
	%reg_95 = phi i32 [ %reg_94, %Block3 ], [ 10, %Block4 ]
	call void @putch(i32 %reg_95)
	ret i32 0
}
