import io, pathlib, sys, urllib.request, zipfile
root = pathlib.Path(sys.argv[1])
revision = sys.argv[2]
print("  Downloading pinned contracts: " + revision, flush=True)
url = "https://codeload.github.com/vincentteuben/PocketOS-Contracts/zip/" + revision
with urllib.request.urlopen(url, timeout=30) as response:
    data = response.read()
    print(f"  Downloaded {len(data)} bytes; extracting...", flush=True)
    archive = zipfile.ZipFile(io.BytesIO(data))
for item in archive.infolist():
    parts = pathlib.PurePosixPath(item.filename).parts[1:]
    if not parts or item.is_dir():
        continue
    if ".." in parts:
        raise ValueError("Invalid archive path")
    target = root.joinpath(*parts)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(archive.read(item))
if not (root / "Display.h").is_file() or not (root / "Touch.h").is_file():
    raise RuntimeError("Required contract headers not found")
print("  Contracts ready.", flush=True)
