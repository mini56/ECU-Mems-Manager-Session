"""Test the real snapshot orchestration with mocked enumerators on Linux."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent
source = (root.parent / "serial_adapters.c").read_text(encoding="utf-8")
start = source.index("static bool snapshot(")
end = source.index("bool mems_manager_list_serial_adapters", start)
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p / "snapshot.inc").write_text(source[start:end], encoding="utf-8")
    exe = p / "snapshot_test"
    subprocess.run([os.environ.get("CC", "clang"), "-std=c11", "-Wall", "-Wextra", "-Werror",
                    "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                    "-I", tmp, str(root / "serial_snapshot_selftest.c"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
