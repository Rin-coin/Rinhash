#!/usr/bin/env python3
"""Generate deterministic vectors using the pinned legacy Go implementation."""
import argparse
import pathlib
import re
import subprocess
import tempfile

REVISION = "cafd6281782aae271279a7d8be257ecb1f5c5bde"
REPO = "https://github.com/Rin-coin/go-rinhash.git"

def main():
    p = argparse.ArgumentParser()
    p.add_argument("output", type=pathlib.Path)
    p.add_argument("--checkout", type=pathlib.Path)
    args = p.parse_args()
    source = pathlib.Path(__file__).resolve().parent / "oracle" / "main.go"
    with tempfile.TemporaryDirectory() as d:
        checkout = pathlib.Path(d) / "legacy"
        subprocess.run(["git", "clone", "--no-checkout", str(args.checkout.resolve()) if args.checkout else REPO, str(checkout)], check=True)
        subprocess.run(["git", "-C", str(checkout), "checkout", "--detach", REVISION], check=True)
        if subprocess.check_output(["git","-C",str(checkout),"rev-parse","HEAD"],text=True).strip() != REVISION:
            raise RuntimeError("oracle revision mismatch")
        (checkout / "vector_oracle.go").write_bytes(source.read_bytes())
        result = subprocess.check_output(["go","run","-mod=readonly","vector_oracle.go"],cwd=checkout,text=True)
        lines = result.splitlines()
        if len(lines) != 771 or any(not re.fullmatch(r"[0-9a-f]{160} [0-9a-f]{64}", line) for line in lines):
            raise RuntimeError("invalid oracle output")
        args.output.parent.mkdir(parents=True,exist_ok=True)
        args.output.write_bytes(("\n".join(lines)+"\n").encode("ascii"))

if __name__ == "__main__":
    main()
