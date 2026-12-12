"""Fetch accepted ATUM; build the local RAITH kernel for Xtensa."""
Import("env")
from pathlib import Path
import re, struct, subprocess, zlib, sys
project=Path(env.subst("$PROJECT_DIR"))
root=project/".pio"/"cardputer-deps"
root.mkdir(parents=True,exist_ok=True)
for name,repo,rev in [
    ("atum-ports","vincentteuben/atum-ports","1f418f996172b546ab9c6035d082daa0d60745ad"),
]:
    path=root/name
    if not (path/".git").is_dir():
        subprocess.check_call(["git","clone","--no-checkout","https://github.com/"+repo+".git",str(path)])
    if subprocess.call(["git","-C",str(path),"checkout","--detach",rev]):
        subprocess.check_call(["git","-C",str(path),"fetch","origin",rev])
        subprocess.check_call(["git","-C",str(path),"checkout","--detach",rev])
env.Prepend(CPPPATH=[str(root/"atum-ports/targets/cardputer-adv/include"),str(root/"atum-ports/targets/cardputer-adv/src"),str(project/"include")])
build=Path(env.subst("$BUILD_DIR")).resolve()
build.mkdir(parents=True,exist_ok=True)
package=env.PioPlatform().get_package_dir("toolchain-xtensa-esp32s3")
if not package: raise RuntimeError("Missing Xtensa-S3 toolchain")
def tool(name):
    p=Path(package)/"bin"/("xtensa-esp32s3-elf-"+name)
    return str(p if p.exists() else p.with_suffix(".exe"))
obj=build/"raith.o"
elf=build/"raith-flat.elf"
raw=build/"raith.bin"
script=build/"raith-flat.ld"
script.write_text("ENTRY(kernel)\nSECTIONS { . = 0; .text : { *(.literal .literal.*) *(.text.kernel) *(.text .text.*) } }\n")
subprocess.check_call([tool("g++"),"-std=c++11","-c","-O2","-ffreestanding",
    "-fno-exceptions","-fno-rtti","-fno-stack-protector","-fno-unwind-tables",
    "-fno-asynchronous-unwind-tables","-fno-builtin","-fno-jump-tables",
    "-mtext-section-literals","-I"+str(project/"include"),
    str(project/"kernel/flat.cpp"),"-o",str(obj)])
# Only PC-relative instruction fixups within the code are allowed.
relocs=subprocess.check_output([tool("objdump"),"-r","-j",".text.kernel",str(obj)],text=True)
for line in relocs.splitlines():
    m=re.match(r"^\s*[0-9a-fA-F]+\s+(R_XTENSA_\S+)\s+(\S+)",line)
    if m and not (m[1]=="R_XTENSA_SLOT0_OP" and m[2].startswith(".text.kernel")):
        raise RuntimeError("Non-flat kernel relocation: "+line)
subprocess.check_call([tool("ld"),"-T",str(script),"--no-undefined","-o",str(elf),str(obj)])
sections=subprocess.check_output([tool("objdump"),"-h",str(elf)],text=True)
for line in sections.splitlines():
    m=re.match(r"^\s*\d+\s+(\.\S+)\s+([0-9a-fA-F]+)",line)
    if m and int(m[2],16) and m[1].startswith((".rodata",".data",".bss",".literal",".got",".plt")):
        raise RuntimeError("Unexpected kernel section: "+line)
symbols=subprocess.check_output([tool("nm"),"-P",str(elf)],text=True)
entry=[line.split() for line in symbols.splitlines() if line.split() and line.split()[0]=="kernel"]
if len(entry)!=1: raise RuntimeError("Missing kernel symbol")
offset=int(entry[0][2],16)
disasm=subprocess.check_output([tool("objdump"),"-d","-j",".text",str(elf)],text=True)
if not re.search(r"\bentry\s",disasm) or not re.search(r"\bretw(?:\.n)?\b",disasm):
    raise RuntimeError("Wrong Xtensa ABI")
subprocess.check_call([tool("objcopy"),"-O","binary","-j",".text",str(elf),str(raw)])
payload=raw.read_bytes()
if not 0<len(payload)<=1004 or offset%4 or offset>=len(payload):
    raise RuntimeError("Kernel size or entry invalid")
image=struct.pack("<4sHHIII",b"BOOT",2,5,len(payload),offset,zlib.crc32(payload))+payload
(build/"raith.img").write_bytes(image)
(build/"cardputer_raith_image.h").write_text("#pragma once\n#include <stdint.h>\nstatic const uint8_t cardputer_raith_image[]={"+",".join("0x%02x"%b for b in image)+"};\n")
subprocess.check_call([sys.executable, str(project/"llm/crown-micro/prepare.py"), str(project/".pio/game-deps"), str(build)])
env.Append(CPPPATH=[str(build)])
print("RAITH image:",len(image),"bytes; entry",offset,"CRC32",hex(zlib.crc32(payload)))
