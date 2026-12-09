Import("env")
import subprocess
def build_llm(*args, **kwargs):
    subprocess.check_call(["sh", "llm/build.sh"], cwd=env.subst("$PROJECT_DIR"))
env.AddCustomTarget("llm", None, build_llm, title="Build RAITH LLM WASM")
env.AddCustomTarget("llm_graphics", None, lambda *args, **kwargs: subprocess.check_call(["sh", "llm/build.sh", "--graphics"], cwd=env.subst("$PROJECT_DIR")), title="Build RAITH LLM graphics WASM")
