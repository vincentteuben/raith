Import("env")
import os, subprocess
root = os.path.join(env.subst("$PROJECT_DIR"), ".pio", "contracts")
if not os.path.isdir(os.path.join(root, ".git")):
    subprocess.check_call(["git", "clone", "https://github.com/vincentteuben/PocketOS-Contracts.git", root])
subprocess.check_call(["git", "-C", root, "checkout", "--detach", "b84042492a00d497d0939b10d534b3abf23e6bcb"])
env.Append(CPPPATH=[root])
