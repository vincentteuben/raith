Import("env")
import os
import pathlib
import shutil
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

# The pinned platformio/windows_x86 toolchain targets 32-bit x86.
# Pre-scripts run before PlatformIO initializes the compiler PATH.
arch = "i686-w64-mingw32"
candidates = [search / arch] + list(search.rglob(arch))
if not candidates or not any((p / "include" / "SDL3" / "SDL.h").is_file() for p in candidates):
    candidates.append(search)
sdk = next((p for p in candidates if (p / "include" / "SDL3" / "SDL.h").is_file() and (p / "lib" / "libSDL3.dll.a").is_file()), None)
if sdk is None:
    raise RuntimeError("SDL3 MinGW SDK not found for " + arch + ": " + str(search))
env.Append(CPPPATH=[str(sdk / "include")])
# Pass the import archive as a SCons File node, preserving its full path.
# A bare library name would be converted to -lSDL3.
env.Append(LIBS=[env.File(str(sdk / "lib" / "libSDL3.dll.a"))])
dll = sdk / "bin" / "SDL3.dll"
if not dll.is_file():
    raise RuntimeError("SDL3.dll not found: " + str(dll))
def copy_runtime(source, target, env):
    shutil.copy2(str(dll), str(pathlib.Path(str(target[0])).parent / "SDL3.dll"))
env.AddPostAction("$BUILD_DIR/${PROGNAME}$PROGSUFFIX", copy_runtime)
