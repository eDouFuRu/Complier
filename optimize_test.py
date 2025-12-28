import argparse
import subprocess
import os
import shutil


def pick_clang():
    """Pick an available clang executable."""
    for cand in ("clang-15", "clang"):
        p = shutil.which(cand)
        if p:
            return cand
    return None


CLANG = pick_clang()
if CLANG is None:
    raise SystemExit("clang not found in PATH")

def execute(command):
    # 修复：添加 errors='replace' 处理编码问题
    try:
        result = subprocess.run(command, capture_output=True, text=True, errors='replace')
        return result
    except Exception as e:
        print(f"\033[91mError executing command: {command}\033[0m")
        print(f"Exception: {e}")
        # 返回一个模拟的失败结果
        class FakeResult:
            returncode = 1
            stdout = ""
            stderr = str(e)
        return FakeResult()

def execute_with_stdin_out(command):
    return os.system(command)%255

def check_file(file1,file2):
    try:
        result = execute(["diff","--strip-trailing-cr",file1,file2,"-b"])
    except Exception as e:
        print("\033[91mUnknown Error on \033[0m"+file1+", \033[91mPlease check your output file\033[0m")
        return 1
    else:
        return result.returncode

def add_returncode(file,ret):
    need_newline = False
    try:
        with open(file, "r", errors='replace') as f:
            content = f.read()
            if len(content) > 0:
                if not content.endswith("\n"):
                    need_newline = True
    except Exception as e:
        print("\033[91mUnknown Error on \033[0m"+file+", \033[91mPlease check your output file\033[0m")
        return False

    with open(file, "a+") as f:
        if need_newline:
            f.write("\n")
        f.write(str(ret))
        f.write("\n")
    return False

def execute_ir(input,output,opt,stdin,stdout,testout):
    result = execute(["timeout","10","./bin/compiler","-llvm","-o",output,opt,input])
    if(result.returncode != 0):
        print("\033[93mCompile Error on \033[0m"+input)
        if result.stderr:
            print(f"  stderr: {result.stderr[:200]}")  # 只打印前200字符
        return 0
    
    result = execute([CLANG,output,"-c","-o","tmp.o","-w"])
    if(result.returncode != 0):
        print("\033[93mOutPut Error on \033[0m"+input)
        return 0
        
    result = execute([CLANG,"-static","tmp.o","lib/libsysy_x86.a"])
    if(result.returncode != 0):
        result = execute(["rm","-rf","tmp.o"])
        print("\033[93mLink Error on \033[0m"+input)
        return 0
    
    execute(["rm","-rf","tmp.o"])
    result = 0
    if(stdin=="none"):
        result = execute_with_stdin_out("timeout 1 ./a.out > "+testout + " 2>/dev/null")
    else:
        result = execute_with_stdin_out("timeout 1 ./a.out < "+stdin+" > "+testout + " 2>/dev/null")
    if(result == 124):
        print("\033[93mTime Limit Execced on \033[0m"+input)
        return 0
    elif(result == 139):
        print("\033[95mRunTime Error on \033[0m"+input)
        return 0
    
    add_returncode(testout,result)
    
    if(check_file(testout,stdout)==0):
        print("\033[92mCorrect Answer on \033[0m"+input)
        return 1
    else:
        print("\033[91mWrong Answer on \033[0m"+input)
        return 0

input_folders = ["basic_mem2reg","mem2reg","eliUnreachablebb","inline","adce"]
output_folder = "test_output"
opt_arg = "-O1"

# 确保输出目录存在
if not os.path.exists(output_folder):
    os.makedirs(output_folder)

for input_name in input_folders: 
    input_folder = "testcase/optimize/" + input_name
    
    if not os.path.exists(input_folder):
        print(f"\033[93mWarning: {input_folder} does not exist, skipping...\033[0m")
        continue
    
    print(f"\n\033[96m========== Testing {input_name} ==========\033[0m")
       
    for file in os.listdir(input_folder):
        if(file.endswith(".sy")):
            name = file.split(".")[0]
            input = name+".in"
            output = name+".out"
            if(os.path.exists(input_folder + '/' + name + ".in")):
                execute_ir(input_folder+'/'+file, output_folder+'/'+name+".ll", opt_arg, input_folder+'/'+input, input_folder+'/'+output, "tmp.out")
            else:
                execute_ir(input_folder+'/'+file, output_folder+'/'+name+".ll", opt_arg, "none", input_folder+'/'+output, "tmp.out")
            if(input_name=="eliUnreachablebb"):
                result_ll = name + ".ll"
                stats = os.stat(output_folder+"/"+result_ll)
                if(stats.st_size > 8000):
                    print("\033[91mOptimize Test Failed on\033[0m"+file)    
                else:
                    print("\033[92mOptimize Test Passed on \033[0m"+file)   
            if(input_name=="basic_mem2reg"):
                result_ll = name + ".ll"
                is_alloca=0
                with open(output_folder+"/"+result_ll, errors='replace') as res:
                    try:
                        resfile = res.readlines()
                    except Exception as e:
                        print("\033[91mUnknown Error on \033[0m"+result_ll+", \033[91mPlease check your output file\033[0m")
                    else:
                        for line in resfile:
                            if "alloca" in line:
                                print("\033[91mOptimize Test Failed on \033[0m"+file)
                                is_alloca=1
                                break  
                        if(is_alloca==0):
                            print("\033[92mOptimize Test Passed on \033[0m"+file)  

            if(input_name=="inline"):
                # Inline test: ensure call to the tiny helper is eliminated.
                result_ll = name + ".ll"
                with open(output_folder+"/"+result_ll) as res:
                    try:
                        resfile = res.read()
                    except Exception as e:
                        print("\033[91mUnknown Error on \033[0m"+result_ll+", \033[91mPlease check your output file\033[0m")
                    else:
                        if "call i32 @add1" in resfile:
                            print("\033[91mOptimize Test Failed on \033[0m"+file)
                        else:
                            print("\033[92mOptimize Test Passed on \033[0m"+file)
    
os.system("rm -f tmp.out")
os.system("rm -f a.out")