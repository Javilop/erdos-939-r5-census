#!/usr/bin/env python3
"""Check the two #939 witnesses from source and perform a fresh Lean kernel replay."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess as sp
from tempfile import TemporaryDirectory
import time
from urllib.request import urlopen

ROOT = Path(__file__).resolve().parent
MODULES = ["Witnesses939"]
REPORTS = ["first", "second", "different"]
PINS = dict(line.split() for line in (ROOT / "revisions.txt").read_text().splitlines())
FLAGS = ["lean", "-j1", "-s65520", "-E", "hasSorry", "-DwarningAsError=true", "-Dformat.width=1000000"]

def require(flag, why):
    if not flag:
        raise RuntimeError(why)

def digest(data):
    return hashlib.sha256(data).hexdigest()

def retry(fn):
    for num in range(3):
        try:
            return fn()
        except (OSError, sp.CalledProcessError):
            if num == 2:
                raise
            time.sleep(3 * (num + 1))

def sources(online):
    src = (ROOT / 'Witnesses939.lean').read_text()
    require('sorry' not in src and 'native_decide' not in src, 'Unexpected tactic')
    return re.findall(r"^import (Mathlib\.[\w.]+)$",src,re.M)

def run(wd,*args):
    return sp.check_output(args,cwd=wd,text=True,stderr=sp.STDOUT).strip()

def checkout(dst, url, sha):
    require(re.fullmatch(r"https://github\.com/[\w.-]+/[\w.-]+/?",url) and
            re.fullmatch(r"[a-f0-9]{40}",sha), "Dependency URL or revision")
    dst.mkdir(parents=True)
    run(dst,"git","init","-q")
    run(dst,"git","remote","add","origin",url)
    retry(lambda:sp.run(["git","fetch","--depth=1","--no-tags","origin",sha],cwd=dst,check=True))
    run(dst,"git","checkout","-q","--detach",sha)
    require(run(dst,"git","rev-parse","HEAD") == sha,"Bad dependency revision")
    print("Pinned", dst.name, sha)

def libraries(work,modules,local):
    require(len(PINS) == 8 and PINS["mathlib"] == "fc4f59e577feb1a4956671bc04ac18aaaf8cd842", "Unexpected pins")
    if local:
        libs = Path(local).resolve()
        require((libs / "revisions.txt").read_bytes() == (ROOT / "revisions.txt").read_bytes(),"Cache revision list")
        require((libs / "complete").is_file() and all((libs / name).is_dir() for name in PINS), "Incomplete cache")
        print("Using existing Mathlib cache at pinned revisions")
        return [libs / name for name in PINS]
    mathlib = work / "mathlib"
    checkout(mathlib,"https://github.com/leanprover-community/mathlib4",PINS["mathlib"])
    require((mathlib/"lean-toolchain").read_text().strip() == (ROOT/"lean-toolchain").read_text().strip(),"Lean version")
    manifest_bytes = (mathlib/"lake-manifest.json").read_bytes()
    require(digest(manifest_bytes) == "11887e45895bc6c521059db7957e78e9fd7aec1884e8c931db4a42be6c1af9b5",
            "Mathlib manifest digest")
    packages = json.loads(manifest_bytes)["packages"]
    expected = {n:r for n,r in PINS.items() if n!="mathlib"}
    # Cli is used by Lake tooling. The local proof does not import it.
    expected["Cli"] = "50810f72af7618bee62fe9800dc26e806c188703"
    require({x["name"]:x["rev"] for x in packages} == expected,"Unexpected dependency")
    dirs = [mathlib]
    for x in packages:
        dest = mathlib/".lake/packages"/x["name"]
        checkout(dest,x["url"],x["rev"])
        dirs.append(dest)
    os.environ["MATHLIB_CACHE_DIR"] = str(work/"cache")
    retry(lambda:sp.run(["lake","exe","cache","get",*modules],cwd=mathlib,check=True))
    for root in dirs:
        rev = PINS["mathlib"] if root == mathlib else expected[root.name]
        require(run(root,"git","rev-parse","HEAD") == rev,"Dependency revision changed")
        require(not run(root,"git","status","--porcelain","--untracked-files=no"),"Dependency changed")
    return [p / ".lake/build/lib/lean" for p in dirs]

def reports_ok(t):
    expect = [f"'Erdos939.{name}' depends on axioms: [propext, Classical.choice, Quot.sound]" for name in REPORTS]
    return t.strip().splitlines() == expect

def proof(wd,libs):
    wd.mkdir()
    os.environ["LEAN_PATH"] = os.pathsep.join(map(str,[wd,*libs]))
    for mod in MODULES:
        shutil.copyfile(ROOT/(mod+".lean"),wd/(mod+".lean"))
        result = sp.run([*FLAGS,"-o",mod+".olean",mod+".lean"],cwd=wd,stdout=sp.PIPE,stderr=sp.STDOUT,text=True)
        if result.stdout:
            print(result.stdout)
        require(not result.returncode, "Build error in " + mod)
        print("PASS source", mod)
    require(reports_ok(result.stdout) and not reports_ok("") and not reports_ok(result.stdout.replace("propext","sorryAx",1)),
            "Axiom audit failure")
    print("PASS",len(REPORTS),"axiom reports plus two negative controls")
    sp.run(["leanchecker","--fresh","-v","Witnesses939"],cwd=wd,check=True)
    print("PASS fresh kernel replay of witnesses and their dependencies")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--local-cache", type=Path, help="Prebuilt offline cache layout described in README")
    parser.add_argument("--sources-only",action="store_true",help="Check imports only")
    opt=parser.parse_args()
    modules=sources(not opt.local_cache and not opt.sources_only)
    if opt.sources_only:
        return
    os.environ.update(LEAN_NUM_THREADS="1", OMP_NUM_THREADS="1")
    require("611c117bfaf7b7ae1cfcf246ce6fba31e8f509e9" in run(ROOT,"lean","--version"),"Wrong Lean")
    with TemporaryDirectory(prefix="witness939-") as tmp:
        work=Path(tmp)
        proof(work/"fresh",libraries(work,modules,opt.local_cache))

if __name__=="__main__":
    main()
