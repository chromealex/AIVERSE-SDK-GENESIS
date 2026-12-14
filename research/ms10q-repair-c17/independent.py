"""Invoke the unchanged C13 reader in memory against a local commit."""
from pathlib import Path
import subprocess
import sys
import types

def source(name):
    key="63f99a5aee018734264ae0fb8067a2927d10da7b:research/ms10q-repair-c13/"+name+".py"
    return compile(subprocess.check_output(["git","show",key]),name+".py","exec")

probe=types.ModuleType("probe")
probe.__file__=str(Path(__file__).with_name("probe.py"))
sys.modules["probe"]=probe
exec(source("probe"),vars(probe))
exec(source("review"),{"__name__":"__main__"})
