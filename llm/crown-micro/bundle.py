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

# Self-contained word transport experiments; dictionary overhead is included.
from wordcodec import encode, decode
word_stats={}
for width in (8,12):
    dictionary=pathlib.Path(f"llm/crown-micro/words{width}.txt").read_text().split()
    payload=encode(packed,dictionary,width)
    assert decode(payload,dictionary,width,len(packed))==packed
    dictionary_text=" ".join(dictionary)
    payload_text=" ".join(payload)
    decoder=(
        'const dictionary="'+dictionary_text+'".split(" ");\n'
        'const words="'+payload_text+'".split(" ");\n'
        'const width='+str(width)+', size='+str(len(packed))+';\n'
        'const index=new Map(dictionary.map((word,i)=>[word,i]));\n'
        'if(dictionary.length!==(1<<width)||index.size!==dictionary.length||words.length!==Math.ceil(size*8/width))throw Error("word count");\n'
        'const p=new Uint8Array(size);let acc=0,bits=0,pos=0;\n'
        'for(const word of words){const v=index.get(word);if(v===undefined)throw Error("unknown word");acc=(acc<<width)|v;bits+=width;while(bits>=8&&pos<size){bits-=8;p[pos++]=(acc>>bits)&255}acc&=(1<<bits)-1;}\n'
        'if(pos!==size||acc!==0)throw Error("word padding");'
    )
    needle='const p=Uint8Array.from(atob("'+packed64+'"),x=>x.charCodeAt(0));'
    assert needle in compact
    html=compact.replace(needle,decoder)
    name=f"raith-crown-words{width}.html"
    (out/name).write_text(html)
    word_stats[str(width)]={"dictionary_words":len(dictionary),"payload_words":len(payload),"dictionary_chars":len(dictionary_text),"payload_chars":len(payload_text),"html_bytes":len(html.encode("utf-8"))}
    print(name,word_stats[str(width)])
manifest["word_codecs"]=word_stats
(out/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
