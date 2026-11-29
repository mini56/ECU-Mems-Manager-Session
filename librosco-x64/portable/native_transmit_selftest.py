"""Compile exact production transmit functions with simulated driver calls."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent
for family in ("mems2j", "mems3"):
    source = (root.parent / (family + "_session.c")).read_text(encoding="utf-8")
    start = source.index("static bool transmit(")
    end = source.index("\n}", start) + 3
    with tempfile.TemporaryDirectory() as tmp:
        p = Path(tmp)
        (p / "tx.inc").write_text(source[start:end], encoding="utf-8")
        exe = p / "tx_test"
        subprocess.run([os.environ.get("CC", "clang"), "-std=c11", "-Wall", "-Wextra",
                        "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                        "-I", tmp, str(root / "native_transmit_selftest.c"), "-o", str(exe)], check=True)
        print(family, flush=True)
        subprocess.run([str(exe)], check=True)
