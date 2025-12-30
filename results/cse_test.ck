Input file: /home/doufuru/project/Lexical_Analyzer/optcases/cse//test.ll
Step: -check
Output: standard output
Optimize level: 0

cse:
    domtree_cse:
        Function: func, Block: Block5
            -> %reg_334 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式（定义在支配块 Block0 中）
        Function: func, Block: Block8
            -> %reg_369 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式（定义在支配块 Block0 中）
        Function: func, Block: Block11
            -> %reg_404 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式（定义在支配块 Block0 中）
        Function: func, Block: Block14
            -> %reg_439 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式（定义在支配块 Block0 中）
        Function: func, Block: Block17
            -> %reg_474 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式（定义在支配块 Block0 中）
        Function: func, Block: Block20
            -> %reg_509 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式（定义在支配块 Block0 中）
        Function: func, Block: Block23
            -> %reg_544 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式（定义在支配块 Block0 中）
        Function: func, Block: Block26
            -> %reg_579 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式（定义在支配块 Block0 中）
        Function: main, Block: Block3
            -> %reg_54 = add(%reg_4, %reg_6) 是 %reg_21 的公共子表达式（定义在支配块 Block0 中）
        Function: main, Block: Block3
            -> %reg_60 = add(%reg_6, %reg_8) 是 %reg_25 的公共子表达式（定义在支配块 Block0 中）
        Function: main, Block: Block3
            -> %reg_72 = mul(%reg_6) 是 %reg_34 的公共子表达式（定义在支配块 Block0 中）
        Function: main, Block: Block3
            -> %reg_79 = mul(%reg_6) 是 %reg_30 的公共子表达式（定义在支配块 Block0 中）
    local_cse:
        Function: func, Block: Block0
            -> %reg_614 = add(%reg_1, %reg_2) 是 %reg_43 的公共子表达式

licm:
    invariant_load:
        Function: func, Block: Block1
            -> %reg_36 = 从全局变量 @loopCount 的 load 可以被提升
    scalar_invariant:
        Function: func, Block: Block5
            -> %reg_334 = 标量指令是循环不变的但未被提升
