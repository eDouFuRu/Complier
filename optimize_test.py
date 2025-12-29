import argparse
import subprocess
import os
import shutil


def pick_clang():
    """Pick an available clang executable.

    The original script hard-codes clang-15, but many environments only have `clang`.
    """
    for cand in ("clang-15", "clang"):
        p = shutil.which(cand)
        if p:
            return cand
    return None


CLANG = pick_clang()
if CLANG is None:
    raise SystemExit("clang not found in PATH (tried clang-15 and clang). Please install clang or adjust optimize_test.py")

def execute(command):
    return subprocess.run(command, capture_output=True, text=True)

def execute_with_stdin_out(command):
    return os.system(command)%255

def check_file(file1,file2):
    try:
        result = execute(["diff","--strip-trailing-cr",file1,file2,"-b"])
    except Exception as e:
        print("\033[91mUnknown Error on \033[0m"+file1+", \033[91mPlease check your output file\033[0m")
        return 1
    else:
        # print(result)
        return result.returncode

def add_returncode(file,ret):
    need_newline = False
    with open(file, "r") as f:
        try:
            content = f.read()
        except Exception as e:
            print("\033[91mUnknown Error on \033[0m"+file+", \033[91mPlease check your output file\033[0m")
            return False
        else:
            if len(content) > 0:
                if not content.endswith("\n"):
                    need_newline = True

    with open(file, "a+") as f:
        if need_newline:
            f.write("\n")
        f.write(str(ret))
        f.write("\n")
    return False

# 测试用例的返回值的不要为124或139，否则会导致测试程序误判

def execute_ir(input,output,opt,stdin,stdout,testout):
    result = execute(["timeout","10","./bin/compiler","-llvm","-o",output,opt,input])
    if(result.returncode != 0):
        print("\033[93mCompile Error on \033[0m"+input)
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

input_folders = ["basic_mem2reg","mem2reg","eliUnreachablebb","inline","adce","scalar_cse","sccp","scalar_licm"]
output_folder = "test_output"
opt_arg = "-O1"

for input_name in input_folders: 
    input_folder = "testcase/optimize/" + input_name   
    group_out_dir = os.path.join(output_folder, input_name)
    os.makedirs(group_out_dir, exist_ok=True)
    for file in os.listdir(input_folder):
        if(file.endswith(".sy")):
            name = file.split(".")[0]
            input = name+".in"
            output = name+".out"
            out_ll = os.path.join(group_out_dir, name + ".ll")
            if os.path.exists(out_ll):
                os.remove(out_ll)
            if(os.path.exists(input_folder + '/' + name + ".in")):
                ok = execute_ir(input_folder+'/'+file, out_ll, opt_arg, input_folder+'/'+input, input_folder+'/'+output, "tmp.out")
            else:
                ok = execute_ir(input_folder+'/'+file, out_ll, opt_arg, "none", input_folder+'/'+output, "tmp.out")

            # If compilation/execution failed, don't run structure checks on stale outputs.
            if ok == 0:
                continue

            # ================= Structural checks & unified reporting =================
            result_ll = os.path.join(group_out_dir, name + ".ll")
            passed = True
            fail_reason = ""

            if input_name == "eliUnreachablebb":
                stats = os.stat(result_ll)
                if stats.st_size > 8000:
                    passed = False
                    fail_reason = "output too large (unreachable blocks likely not removed)"

            elif input_name == "basic_mem2reg":
                try:
                    with open(result_ll) as res:
                        resfile = res.read()
                except Exception as e:
                    passed = False
                    fail_reason = f"cannot read output ll: {e}"
                else:
                    if "alloca" in resfile:
                        passed = False
                        fail_reason = "still contains 'alloca'"

            elif input_name == "inline":
                # Inline test: ensure call to the tiny helper is eliminated.
                try:
                    with open(result_ll) as res:
                        resfile = res.read()
                except Exception as e:
                    passed = False
                    fail_reason = f"cannot read output ll: {e}"
                else:
                    if "call i32 @add1" in resfile:
                        passed = False
                        fail_reason = "still has 'call i32 @add1'"

            # Other groups (mem2reg/adce/scalar_cse/sccp/scalar_licm...) currently do not
            # have additional structural checks here, but we still report Passed/Failed.

            if passed:
                print("\033[92mOptimize Test Passed on \033[0m" + file)
            else:
                # Keep message compact; reason helps debugging.
                print("\033[91mOptimize Test Failed on \033[0m" + file + (" (" + fail_reason + ")" if fail_reason else ""))
    
os.system("rm tmp.out")
os.system("rm a.out")
