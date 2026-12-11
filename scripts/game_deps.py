Import("env")
import os
import subprocess

root = os.path.join(env.subst("$PROJECT_DIR"), ".pio", "game-deps")

def checkout(name, url, revision):
    path = os.path.join(root, name)
    if not os.path.isdir(os.path.join(path, ".git")):
        os.makedirs(root, exist_ok=True)
        subprocess.check_call(["git", "clone", url, path])
    try:
        subprocess.check_call(["git", "-C", path, "cat-file", "-e", revision + "^{commit}"],
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except subprocess.CalledProcessError:
        subprocess.check_call(["git", "-C", path, "fetch", "origin", revision])
    pinned = subprocess.check_output(["git", "-C", path, "rev-parse", revision + "^{commit}"], text=True).strip()
    current = subprocess.check_output(["git", "-C", path, "rev-parse", "HEAD"], text=True).strip()
    if current != pinned:
        subprocess.check_call(["git", "-C", path, "checkout", "--detach", revision])
    return path

rasta = checkout("rasta", "https://github.com/vincentteuben/rasta.git",
                 "c614e76c3ce530ec45152298b553bc685d46770a")
kehmra = checkout("kehmra", "https://github.com/vincentteuben/kehmra.git",
                  "1930c98814d23299bdccf5d8e73a69babee9b294")
xml = checkout("tinyxml2", "https://github.com/leethomason/tinyxml2.git", "10.0.0")
env.Append(CPPPATH=[os.path.join(rasta, "include"), os.path.join(kehmra, "include"),
                    os.path.join(kehmra, "src"), xml])
