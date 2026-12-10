"""Build-time only: extract the pinned KEHMRA geometry and compile the original crown.
No XML parser or C++ standard library is needed in the WASM module.
"""
import pathlib, re, sys, xml.etree.ElementTree as ET
deps, out = map(pathlib.Path, sys.argv[1:])
src = (deps / "kehmra/src/kehmra.cpp").read_text()
marker = "\nnamespace {\nusing S=KehmraStatus;"
assert src.count(marker) == 1, "KEHMRA geometry boundary changed"
core = src.split(marker)[0]
for header in ("map", "string", "ctype.h", '"tinyxml2.h"'):
    line = '#include ' + (header if header.startswith('"') else '<' + header + '>') + '\n'
    assert core.count(line) == 1
    core = core.replace(line, "")
(out / "kehmra_geometry.cpp").write_text(core)
svg = (deps / "kehmra/design/crown.svg").read_text()
root = ET.fromstring(svg)
ns = "{http://www.w3.org/2000/svg}"
assert root.attrib["viewBox"] == "0 0 122.50537 122.5051"
g = root.find(ns+"g")
inner = g.find(ns+"g")
assert g.attrib["transform"] == "translate(-34.481243,-43.306101)"
assert inner.attrib["transform"] == "matrix(0.37016786,0.37016786,-0.37016786,0.37016786,168.81358,-46.441236)"
shapes = list(inner)
assert [e.tag for e in shapes] == [ns+"path", ns+"circle", ns+"circle", ns+"circle"]
def f(s):
    v = str(s)
    if not any(c in v for c in ".eE"):
        v += ".0"
    return v+"f"
def color(e):
    style = dict(v.split(":",1) for v in e.attrib["style"].split(";") if v)
    assert style["stroke"] == "none" and style["fill-opacity"] == "1"
    assert re.fullmatch(r"#[0-9a-fA-F]{6}",style["fill"])
    return "0x"+style["fill"][1:]+"ffu"
path = shapes[0].attrib["d"]
tokens = re.findall(r"[A-Za-z]|[-+]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][-+]?\d+)?", path)
assert re.sub(r"[\s,]", "", path) == "".join(tokens)
commands = ["k.begin_path();", "float x=0,y=0;"]
i=0
cmd=None
while i<len(tokens):
    if tokens[i].isalpha():
        cmd=tokens[i]; i+=1
    if cmd in ("z","Z"):
        commands.append("k.close_path();")
        assert i==len(tokens)
        break
    assert cmd in ("M","C","c"), cmd
    n=2 if cmd=="M" else 6
    args=tokens[i:i+n]; assert len(args)==n
    assert all(not a.isalpha() for a in args)
    i+=n
    if cmd=="M":
        commands.append("x="+f(args[0])+";y="+f(args[1])+";move(x,y);")
        cmd=None
    else:
        vals=[f(a)+((" + x" if j%2==0 else " + y") if cmd=="c" else "") for j,a in enumerate(args)]
        commands.append("cubic("+",".join(vals)+");")
        commands.append("x="+vals[4]+";y="+vals[5]+";")
commands.append("k.draw_path(KehmraPaint{"+color(shapes[0])+"});")
commands.append("if(k.status()!=KehmraStatus::ok)return k.status();")
for e in shapes[1:]:
    commands.append("ellipse("+",".join([f(e.attrib["cx"]),f(e.attrib["cy"]),f(e.attrib["r"]),color(e)])+");")
    commands.append("if(k.status()!=KehmraStatus::ok)return k.status();")
(out/"crown_commands.inc").write_text("\n".join(commands)+"\n")
assert ')RAITHSVG"' not in svg
(out/"crown_svg.inc").write_text('R"RAITHSVG('+svg+')RAITHSVG"')

# Compile the pinned original KEHMRA glyph outlines, not a substitute font.
font = (deps / "kehmra/src/vector_font.inc").read_text()
glyphs = re.findall(r'R"GLYPH\((.*?)\)GLYPH"', font, re.S)
assert len(glyphs) == 94 and re.search(r'k_glyphs\[\]\s*=\s*\{\s*nullptr,', font)
ops, coords, offsets = [], [], [(0, 0), (0, 0)]
for glyph in glyphs:
    tokens = re.findall(r"[A-Za-z]|[-+]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][-+]?\d+)?", glyph)
    assert re.sub(r"[\s,]", "", glyph) == "".join(tokens)
    i = 0
    cmd = None
    while i < len(tokens):
        if tokens[i].isalpha():
            cmd = tokens[i]
            i += 1
        assert cmd in ("M", "L", "C", "z", "Z"), cmd
        count = {"M":2, "L":2, "C":6, "z":0, "Z":0}[cmd]
        assert i + count <= len(tokens)
        args = tokens[i:i+count]
        assert all(not a.isalpha() for a in args)
        ops.append({"M":0, "L":1, "C":2, "z":3, "Z":3}[cmd])
        coords.extend(f(a) for a in args)
        i += count
        if cmd == "M":
            cmd = "L"
        elif not count:
            cmd = None
    offsets.append((len(ops), len(coords)))
assert len(offsets) == 96 and len(ops) < 65536 and len(coords) < 65536
def array(name, kind, values, n=16):
    return "static constexpr " + kind + " " + name + "[] = {\n" + "\n".join(
        ",".join(values[i:i+n]) + "," for i in range(0, len(values), n)) + "\n};\n"
(out / "font_commands.inc").write_text(
    "// Generated from pinned KEHMRA vector_font.inc; do not edit.\n"
    + array("font_ops", "uint8_t", list(map(str, ops)))
    + array("font_coords", "float", coords, 8)
    + array("font_op_offsets", "uint16_t", [str(a) for a,b in offsets])
    + array("font_coord_offsets", "uint16_t", [str(b) for a,b in offsets]))
