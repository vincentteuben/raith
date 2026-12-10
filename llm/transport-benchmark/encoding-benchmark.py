"""Measure lossless text encodings; install tiktoken for public tokenizer counts."""
import base64, gzip, pathlib, sys
if hasattr(sys,"set_int_max_str_digits"):
    sys.set_int_max_str_digits(0)
b=pathlib.Path(sys.argv[1]).read_bytes()
try:
    import tiktoken
    enc=tiktoken.get_encoding("o200k_base")
except (ImportError, OSError, ValueError):
    enc=None
print("encoding,compressed_bytes,characters,o200k_payload_tokens,digit_triples")
for name,data in [("raw",b),("gzip",gzip.compress(b,mtime=0))]:
    d=str(int.from_bytes(data,"big"))
    d=d.zfill((len(d)+2)//3*3)
    assert int(d).to_bytes(len(data),"big")==data
    for fmt,s in [("base64",base64.b64encode(data).decode()),("base85",base64.b85encode(data).decode()),("hex",data.hex()),("decimal",d)]:
        print(name+"-"+fmt,len(data),len(s),len(enc.encode(s)) if enc else "unavailable",len(s)//3 if fmt=="decimal" else "-",sep=",")

# Optional second argument: generated HTML directory. Include dictionary
# and decoder overhead in total token counts, not just the payload.
if len(sys.argv)>2:
    print("html,utf8_bytes,characters,o200k_total_tokens")
    for p in sorted(pathlib.Path(sys.argv[2]).glob("raith-crown-*.html")):
        s=p.read_text()
        print(p.name,len(s.encode("utf-8")),len(s),len(enc.encode(s)) if enc else "unavailable",sep=",")
