from pathlib import Path
import subprocess
root = Path(".pio/llm-deps")
root.mkdir(parents=True, exist_ok=True)
for name, repo, revision in [
    ("rasta", "vincentteuben/rasta", "c614e76c3ce530ec45152298b553bc685d46770a"),
    ("kehmra", "vincentteuben/kehmra", "1930c98814d23299bdccf5d8e73a69babee9b294"),
    ("tinyxml2", "leethomason/tinyxml2", "10.0.0"),
]:
    path = root / name
    if not (path / ".git").exists():
        subprocess.check_call(["git", "clone", "--no-checkout", "https://github.com/" + repo + ".git", str(path)])
    subprocess.check_call(["git", "-C", str(path), "checkout", "--detach", revision])
