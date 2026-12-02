#!/usr/bin/env python3
"""Build and validate the native x86 or x64 DLL; no application or CI execution."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent

def require(condition, message):
    if not condition:
        raise RuntimeError(message)

def sha256(path):
    with path.open('rb') as stream:
        digest = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(block)
    return digest.hexdigest()

def run(*args):
    print('RUN:', subprocess.list2cmdline([str(x) for x in args]), flush=True)
    subprocess.run([str(x) for x in args], check=True)

def verify(build_dir, manager=None, manager_sha256=None, arch="x64"):
    require(sys.platform == 'win32', 'A native Windows build environment is required.')
    require(arch in ("x64", "x86"), 'Unsupported architecture.')
    require(arch == "x64" or manager is None, 'Session 264 binary compatibility check is x64 only.')
    platform = "x64" if arch == "x64" else "Win32"
    require((manager is None) == (manager_sha256 is None),
            'Supply both --manager and --manager-sha256, or neither.')
    build = Path(build_dir).resolve()
    require(not build.exists(), 'Build directory must not already exist.')
    require(ROOT.parent.resolve() not in (build, *build.parents),
            'Build directory must be outside the source repository.')
    if manager is not None:
        manager = Path(manager).resolve(strict=True)
        require(manager.is_file() and sha256(manager) == manager_sha256.lower(),
                'Manager executable SHA-256 does not match the supplied reference.')
    run(sys.executable, ROOT / 'validate_protocol_guards.py')
    run('cmake', '-S', ROOT, '-B', build, '-G', 'Visual Studio 17 2022', '-A', platform)
    run('cmake', '--build', build, '--config', 'Release', '--parallel', '4')
    run('ctest', '--test-dir', build, '-C', 'Release', '--output-on-failure', '--no-tests=error')
    dll = build / 'Release' / f'mems_manager_{arch}.dll'
    require(dll.is_file(), 'Expected Release DLL not found.')
    from validate_session264_binaries import check_dll, check
    check_dll(dll, arch)
    if manager is not None:
        require(sha256(manager) == manager_sha256.lower(), 'Manager file changed during validation.')
        check(dll, manager)
        print('MANAGER_IMPORT_CHECK_PASS: supplied executable only; no UI or physical test.')
    else:
        print('MANAGER_BINARY_NOT_TESTED: current header contract only; architecture:', arch)
    print('DLL_BUILD_CTEST_PE_PASS:', dll)
    print('SHA256:', sha256(dll))
    print('No installation, release, workflow dispatch or real ECU test performed.')
    return dll

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-dir', required=True, type=Path, help='New directory outside repository')
    parser.add_argument('--manager', type=Path, help='Optional reference Session 264 EXE; never launched')
    parser.add_argument('--manager-sha256', help='Expected SHA-256 from a trusted reference')
    parser.add_argument('--arch', choices=('x86','x64'), default='x64')
    args = parser.parse_args()
    parser_arch = args.arch
    verify(args.build_dir, args.manager, args.manager_sha256, parser_arch)

if __name__ == '__main__':
    main()
