Import("env")
import os
import subprocess

# The standalone iPad build uses .pio/contracts for an extracted ZIP.
# Never clone over that directory or change its contents.
revision = "b84042492a00d497d0939b10d534b3abf23e6bcb"
root = os.path.join(env.subst("$PROJECT_DIR"), ".pio", "contracts-git")
if not os.path.isdir(os.path.join(root, ".git")):
    subprocess.check_call(["git", "clone", "https://github.com/vincentteuben/PocketOS-Contracts.git", root])
current = subprocess.check_output(["git", "-C", root, "rev-parse", "HEAD"], text=True).strip()
if current != revision:
    subprocess.check_call(["git", "-C", root, "checkout", "--detach", revision])
env.Append(CPPPATH=[root])
