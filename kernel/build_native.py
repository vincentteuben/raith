"""Build the real freestanding RAITH entrypoint; reject any relocation."""
import os, pathlib, re, struct, subprocess, sys, tempfile, zlib
root=pathlib.Path(__file__).resolve().parents[1]
output=pathlib.Path(sys.argv[1]).resolve()
output.parent.mkdir(parents=True,exist_ok=True)
cc=os.environ.get('CXX','g++')
machine=subprocess.check_output([cc,'-dumpmachine'],text=True).strip()
arch=(3 if 'mingw' in machine or 'windows' in machine else 1) if machine.startswith('x86_64') else 2 if machine.startswith('aarch64') else 0
if not arch: raise SystemExit('Unsupported native CPU: '+machine)
with tempfile.TemporaryDirectory() as tmp:
    obj=pathlib.Path(tmp)/'kernel.o'
    raw=pathlib.Path(tmp)/'kernel.bin'
    subprocess.run([cc,'-std=c++11','-c','-O2','-ffreestanding','-fPIC',
        '-fno-exceptions','-fno-rtti','-fno-stack-protector','-fno-asynchronous-unwind-tables',
        '-fno-unwind-tables','-fno-builtin','-fno-tree-vectorize',
        *(['-fcf-protection=none'] if arch in (1,3) else []),
        '-I'+str(root/'include'),str(root/'kernel/flat.cpp'),'-o',str(obj)],check=True)
    symbols=subprocess.check_output([os.environ.get('NM','nm'),'-n',str(obj)],text=True)
    assert re.search(r'^0+\s+[Tt]\s+_?kernel\s*$',symbols,re.M),symbols
    reloc=subprocess.check_output([os.environ.get('OBJDUMP','objdump'),'-r','-j','.text.kernel',str(obj)],text=True)
    assert not re.search(r'^\s*[0-9a-fA-F]+\s+\S+',reloc,re.M),reloc
    subprocess.run([os.environ.get('OBJCOPY','objcopy'),'-O','binary','-j','.text.kernel',str(obj),str(raw)],check=True)
    payload=raw.read_bytes()
    assert payload and len(payload)<1024*1024-20
    output.write_bytes(struct.pack('<4sHHIII',b'BOOT',2,arch,len(payload),0,zlib.crc32(payload))+payload)
    print('RAITH flat kernel:',len(payload),'native bytes; no relocations; machine',arch)
