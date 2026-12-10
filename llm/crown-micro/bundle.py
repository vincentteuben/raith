import base64, hashlib, json, pathlib, sys
out=pathlib.Path(sys.argv[1])
b=(out/"raith-crown.wasm").read_bytes()
encoded=base64.b64encode(b).decode("ascii")
h=2166136261
for byte in b:
    h=((h^byte)*16777619)&0xffffffff
(out/"raith-crown.b64").write_text(encoded+"\n")
manifest={"abi":1,"width":800,"height":480,"format":"RGB565","bytes":len(b),"sha256":hashlib.sha256(b).hexdigest(),"fnv1a32":f"{h:08x}","imports":0,"features":["crown","rasta-line","rasta-bitmap-text","kehmra-vector-text"]}
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
template=pathlib.Path("llm/crown-micro/demo.html").read_text()
html=template.replace("__BASE64__",encoded).replace("__BYTES__",str(len(b))).replace("__FNV__",f"0x{h:08x}")
(out/"raith-crown.html").write_text(html)

# Lossless, deterministic compressed transport for interactive hosts.
import gzip
packed=gzip.compress(b,compresslevel=9,mtime=0)
packed64=base64.b64encode(packed).decode("ascii")
chunks=[packed64[i:i+80] for i in range(0,len(packed64),80)]
assert gzip.decompress(packed)==b
(out/"raith-crown.gz.b64").write_text(packed64+"\n")
manifest.update({"gzip_bytes":len(packed),"gzip_base64_chars":len(packed64),"gzip_sha256":hashlib.sha256(packed).hexdigest()})
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
fragment=pathlib.Path("llm/crown-micro/inline.html").read_text()
fragment=fragment.replace("__GZIP_CHUNKS__",json.dumps(chunks,indent=2)).replace("__GZIP_BYTES__",str(len(packed))).replace("__BYTES__",str(len(b))).replace("__FNV__",f"0x{h:08x}").replace("__SHA256__",manifest["sha256"])
(out/"raith-crown-inline.html").write_text(fragment)
(out/"raith-crown-auto.html").write_text('<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>RAITH Crown Micro Auto</title>\n'+fragment)
print("Compressed crown:",len(b),"->",len(packed),"bytes;",len(packed64),"Base64 characters")

# Uncompressed synchronous transport: identical WASM and frame/input code.
sync_template=pathlib.Path("llm/crown-micro/sync.html").read_text()
sync_chunks=[encoded[i:i+80] for i in range(0,len(encoded),80)]
sync=sync_template.replace("__BASE64_CHUNKS__",json.dumps(sync_chunks,indent=2)).replace("__BYTES__",str(len(b))).replace("__FNV__",f"0x{h:08x}")
(out/"raith-crown-sync.html").write_text(sync)

# Compact inline fallback: same gzip bytes and renderer, shorter host adapter.
compact=pathlib.Path("llm/crown-micro/compact.html").read_text().replace("__GZIP_BASE64__",packed64).replace("__BYTES__",str(len(b))).replace("__FNV__",f"0x{h:08x}")
assert len(compact.encode())<len(fragment.encode())
(out/"raith-crown-compact.html").write_text(compact)

# Decimal transport experiment: contiguous digit triples are tokenizer-friendly
# in public o200k/cl100k tokenizers, but actual chat model latency is unverified.
if hasattr(sys,"set_int_max_str_digits"):
    sys.set_int_max_str_digits(0)
digits=str(int.from_bytes(packed,"big"))
digits=digits.zfill((len(digits)+2)//3*3)
assert int(digits).to_bytes(len(packed),"big")==packed
decimal=compact.replace('const p=Uint8Array.from(atob("'+packed64+'"),x=>x.charCodeAt(0));',
    'const hex=BigInt("'+digits+'").toString(16).padStart('+str(len(packed)*2)+',"0");\nconst p=new Uint8Array('+str(len(packed))+');if(hex.length!==p.length*2)throw Error("decimal length");for(let i=0;i<p.length;i++)p[i]=parseInt(hex.slice(2*i,2*i+2),16);')
assert decimal!=compact and packed64 not in decimal
(out/"raith-crown-decimal.html").write_text(decimal)
print("Decimal transport:",len(digits),"digits;",len(digits)//3,"digit triples (tokenizer proxy)")

# Static raw WASM transport. Generate the literal mechanically, never via an LLM.
rows=[",".join(str(v) for v in b[i:i+32]) for i in range(0,len(b),32)]
literal="const RAITH_WASM = new Uint8Array([\n"+",\n".join(rows)+"\n]);"
# The generated variable and HTML contain the identical raw bytes.
assert bytes(int(v) for v in ",".join(rows).split(","))==b
(out/"raith-crown-static.js").write_text(literal+"\n")
static=pathlib.Path("llm/crown-micro/static.html").read_text()
static=static.replace("__WASM_VARIABLE__",literal).replace("__BYTES__",str(len(b))).replace("__FNV__",f"0x{h:08x}")
assert "__WASM_VARIABLE__" not in static
(out/"raith-crown-static.html").write_text(static)
manifest["static_js_bytes"]=len((literal+"\n").encode())
manifest["static_html_bytes"]=len(static.encode())
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")

# Content-addressed installation. Only the installer contains the payload.
storage=pathlib.Path("llm/crown-micro/storage.js").read_text()
storage=storage.replace("__BYTES__",str(len(b))).replace("__FNV_HEX__",manifest["fnv1a32"]).replace("__SHA256__",manifest["sha256"])
installer=pathlib.Path("llm/crown-micro/installer.html").read_text().replace("__STORAGE_JS__",storage)
(out/"raith-install.html").write_text(installer.replace("__PACKED64__",packed64))
(out/"raith-install-file.html").write_text(installer.replace("__PACKED64__",""))
readonly=storage.split("async function writeStorage(b)")[0]
readonly=readonly.replace("openStorage(write=false)","openStorage()").replace('if(!write){absent=true;r.transaction.abort();return;}if(!r.result.objectStoreNames.contains(STORE))r.result.createObjectStore(STORE)','absent=true;r.transaction.abort()')
boot_ui=pathlib.Path("llm/crown-micro/boot-ui.js").read_text()
repair_ui=pathlib.Path("llm/crown-micro/recovery-ui.html").read_text()
repair_js=pathlib.Path("llm/crown-micro/recovery-ui.js").read_text()
def installed_template(name,recovery=False):
    return (pathlib.Path("llm/crown-micro/"+name).read_text()
        .replace("__STORAGE_JS__",storage if recovery else readonly)
        .replace("__BOOT_UI_JS__",boot_ui)
        .replace("__RECOVERY_UI__",repair_ui if recovery else "")
        .replace("__RECOVERY_JS__",repair_js if recovery else ""))
installed=installed_template("installed.html")
(out/"raith-crown-recovery.html").write_text(installed_template("installed.html",True))
assert "readwrite" not in installed and "atob(" not in installed and packed64 not in installed
(out/"raith-crown-installed.html").write_text(installed)
manifest["installation"]={"schema":1,"database":"RAITH_GPU","version":1,"store":"runtime","key":"crown-abi1:"+manifest["sha256"]}
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")

# Generic apps reuse the same installed Crown ABI and exact storage key.
app=installed_template("app-installed.html")
(out/"raith-app-recovery.html").write_text(installed_template("app-installed.html",True))
assert "readwrite" not in app and "atob(" not in app and packed64 not in app
(out/"raith-app-installed.html").write_text(app)
start=app.index("// BEGIN APPLICATION")
end=app.index("// END APPLICATION",start)+len("// END APPLICATION")
maze=pathlib.Path("llm/crown-micro/maze-chase.js").read_text().strip()
(out/"raith-maze-installed.html").write_text(app[:start]+maze+app[end:])

hello=pathlib.Path("llm/crown-micro/hello-world.js").read_text().strip()
(out/"raith-hello-installed.html").write_text(app[:start]+hello+app[end:])
recovery=installed_template("app-installed.html",True)
start=recovery.index("// BEGIN APPLICATION")
end=recovery.index("// END APPLICATION",start)+len("// END APPLICATION")
(out/"raith-hello-recovery.html").write_text(recovery[:start]+hello+recovery[end:])

# Mobile recovery: explicit one-click install, no file input or network.
mobile_ui=pathlib.Path("llm/crown-micro/mobile-ui.html").read_text()
mobile_js=pathlib.Path("llm/crown-micro/mobile-ui.js").read_text().replace("__PACKED64__",packed64)
def mobile_template(name):
    return (pathlib.Path("llm/crown-micro/"+name).read_text()
        .replace("__STORAGE_JS__",storage)
        .replace("__BOOT_UI_JS__",boot_ui.replace("Select the original raith-crown.wasm below.","Tap INSTALL GPU below."))
        .replace("__RECOVERY_UI__",mobile_ui)
        .replace("__RECOVERY_JS__",mobile_js))
(out/"raith-crown-mobile.html").write_text(mobile_template("installed.html"))
(out/"raith-app-mobile.html").write_text(mobile_template("app-installed.html"))
