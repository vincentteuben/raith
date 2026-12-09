Import("env")
import os
import pathlib
import shutil
import subprocess
import urllib.request
import zipfile

root = pathlib.Path(env.subst("$PROJECT_DIR"))
version = "3.2.28"
cache = root / ".pio" / "sdl3"
override = os.environ.get("SDL3_ROOT")
if override:
    search = pathlib.Path(override)
else:
    search = cache / version
    if not (search / ".complete").exists():
        search.mkdir(parents=True, exist_ok=True)
        archive = cache / ("SDL3-" + version + ".zip")
        url = "https://github.com/libsdl-org/SDL/releases/download/release-" + version + "/SDL3-devel-" + version + "-mingw.zip"
        urllib.request.urlretrieve(url, str(archive))
        with zipfile.ZipFile(archive) as z:
            z.extractall(str(search))
        (search / ".complete").touch()

# PlatformIO windows_x86 uses a 32-bit MinGW compiler.
compiler = env.subst("$CXX")
triple = subprocess.check_output([compiler, "-dumpmachine"], env=dict(os.environ, **env["ENV"]), universal_newlines=True).strip()
arch = "x86_64-w64-mingw32" if triple.startswith("x86_64") else "i686-w64-mingw32"
candidates = [search / arch] + list(search.rglob(arch))
if not candidates or not any((p / "include" / "SDL3" / "SDL.h").is_file() for p in candidates):
    candidates.append(search)
sdk = next((p for p in candidates if (p / "include" / "SDL3" / "SDL.h").is_file() and (p / "lib" / "libSDL3.dll.a").is_file()), None)
if sdk is None:
    raise RuntimeError("SDL3 MinGW SDK not found for " + arch + ": " + str(search))
env.Append(CPPPATH=[str(sdk / "include")], LIBPATH=[str(sdk / "lib")], LIBS=["SDL3"])
dll = sdk / "bin" / "SDL3.dll"
if not dll.is_file():
    raise RuntimeError("SDL3.dll not found: " + str(dll))
def copy_runtime(source, target, env):
    shutil.copy2(str(dll), str(pathlib.Path(str(target[0])).parent / "SDL3.dll"))
env.AddPostAction("$BUILD_DIR/${PROGNAME}$PROGSUFFIX", copy_runtime)
