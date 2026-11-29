"""Compile actual receive functions and codecs with simulated driver calls."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent
for family in ("mems2j", "mems3"):
    source = (root.parent / (family + "_session.c")).read_text(encoding="utf-8")
    start = source.index("static bool receive_expected(")
    end = source.index("static bool exchange_frame", start)
    with tempfile.TemporaryDirectory() as tmp:
        p = Path(tmp)
        (p / "rx.inc").write_text(source[start:end], encoding="utf-8")
        exe = p / "rx_test"
        flags = ["-DMEMS3"] if family == "mems3" else []
        subprocess.run([os.environ.get("CC", "clang"), "-std=c11", "-Wall", "-Wextra",
                        "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                        *flags, "-I", tmp, "-I", str(root.parent),
                        str(root / "native_receive_selftest.c"),
                        str(root.parent / "protocol_catalogue.c"), "-o", str(exe)], check=True)
        print(family, flush=True)
        subprocess.run([str(exe)], check=True)
