Input file: /home/doufuru/project/Lexical_Analyzer/optcases/mem2reg//test.ll
Step: -check
Output: standard output
Optimize level: 0

cse:
    domtree_cse:
        Function: main, Block: Block5
            -> %reg_35 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
        Function: main, Block: Block8
            -> %reg_44 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
        Function: main, Block: Block11
            -> %reg_53 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
        Function: main, Block: Block14
            -> %reg_62 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
        Function: main, Block: Block17
            -> %reg_71 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
        Function: main, Block: Block20
            -> %reg_80 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
        Function: main, Block: Block23
            -> %reg_91 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
        Function: main, Block: Block26
            -> %reg_104 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
        Function: main, Block: Block29
            -> %reg_117 = srem(%reg_137) 是 %reg_28 的公共子表达式（定义在支配块 Block2 中）
