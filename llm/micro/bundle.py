import base64, hashlib, json, pathlib, sys
out=pathlib.Path(sys.argv[1])
b=(out/"raith.wasm").read_bytes()
encoded=base64.b64encode(b).decode("ascii")
h=2166136261
for x in b:
    h=((h^x)*16777619)&0xffffffff
manifest=json.loads((out/"manifest.json").read_text())
assert manifest["sha256"]==hashlib.sha256(b).hexdigest()
manifest.update({"fnv1a32":f"{h:08x}","imports":0,"base64_chars":len(encoded)})
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
chunks=[encoded[i:i+80] for i in range(0,len(encoded),80)]
fragment=pathlib.Path("llm/micro/app-template.html").read_text().replace("__CHUNKS__",json.dumps(chunks,indent=2)).replace("__BYTES__",str(len(b))).replace("__FNV__",f"0x{h:08x}")
(out/"raith-app-inline.html").write_text(fragment)
(out/"raith-app.html").write_text('<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>RAITH Micro App</title>\n'+fragment)
