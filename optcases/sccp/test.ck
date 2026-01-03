Input file: /home/doufuru/project/Lexical_Analyzer/optcases/sccp//test.ll
Step: -check
Output: standard output
Optimize level: 0

lsr:
    gep_strength_reduce:
        Function: main, Block: Block2
            -> %reg_16 = getelementptr %reg_9[%reg_748] 其中 %reg_748 = {0, +, 1}
            可以通过强度削减变为:
            - 循环前: ptr = getelementptr %reg_9[0]
            - 循环内: ptr = ptr + (1 * 4 字节)
        Function: main, Block: Block206
            -> %reg_730 = getelementptr %reg_9[%reg_750] 其中 %reg_750 = {0, +, 1}
            可以通过强度削减变为:
            - 循环前: ptr = getelementptr %reg_9[0]
            - 循环内: ptr = ptr + (1 * 4 字节)
