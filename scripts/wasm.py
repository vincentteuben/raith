Import("env")
import os, subprocess
def build_wasm(*args, **kwargs):
    root=env.subst("$PROJECT_DIR")
    out=env.subst("$BUILD_DIR")
    os.makedirs(out,exist_ok=True)
    subprocess.check_call(["clang++","--target=wasm32","-std=c++17","-O2","-ffreestanding","-fno-exceptions","-fno-rtti","-nostdlib","-I"+os.path.join(root,"include"),"-I"+os.path.join(root,".pio","contracts-git"),os.path.join(root,"src","web.cpp"),"-Wl,--no-entry","-Wl,--export=frame","-Wl,--export=pixels","-Wl,--export=pointer","-Wl,--export-memory","-Wl,--allow-undefined","-o",os.path.join(out,"raith.wasm")])
    import shutil
    shutil.copyfile(os.path.join(root,"web","index.html"),os.path.join(out,"index.html"))
env.AddCustomTarget("wasm",None,build_wasm,title="Build iPad WASM")
