import base64, hashlib, json, pathlib, sys
out=pathlib.Path(sys.argv[1])
b=(out/"raith-crown.wasm").read_bytes()
encoded=base64.b64encode(b).decode("ascii")
h=2166136261
for byte in b:
    h=((h^byte)*16777619)&0xffffffff
(out/"raith-crown.b64").write_text(encoded+"\n")
manifest={"abi":1,"width":800,"height":480,"format":"RGB565","bytes":len(b),"sha256":hashlib.sha256(b).hexdigest(),"fnv1a32":f"{h:08x}","imports":0}
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
template=pathlib.Path("llm/crown-micro/demo.html").read_text()
html=template.replace("__BASE64__",encoded).replace("__BYTES__",str(len(b))).replace("__FNV__",f"0x{h:08x}")
(out/"raith-crown.html").write_text(html)
