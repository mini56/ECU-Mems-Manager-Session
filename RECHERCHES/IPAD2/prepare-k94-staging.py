#!/usr/bin/env python3
"""Validate the exact run001 artifact and assemble an experimental Linux RAM bundle.
No device access, Apple firmware modifications or flash commands.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import sys
import zipfile

ARCHIVE_SHA = 'f6741ae30618fa5d95725ac280f2a37bc0c5e2a33dec2d3d17aa248a2145f9d5'
SOURCES = {
    'linux': '2cb402570047acf3536cadc86d25cd5af167e783',
    'cascadia': 'b2f8658411c838b1bffae8cd6cda1a2609add269',
}
RUN_COMMIT = 'd1ba4da4a7449255a608624ccfbd1d7010101b0d'
# Captured from the downloaded original ZIP after comparing the GitHub artifact SHA256.
FILES = {
    'SHA256SUMS': (726, 'b60ec1a41e1199fa753ba7a3b547f14dcefebcc13aa67ab7072489b0c73dd111'),
    'build-version.txt': (68, '0ae582a4e4900b52117e2b760a7426b8cd1fb1519ca6237715bac13f43098563'),
    'build-sources.txt': (97, '18ce4e9a03bc1c6600e0e6f7487ae1a22cb655c82ac7e1459844e84601444e5b'),
    'busybox-package.txt': (232, '3138ab8753f7de28616f030bfb9ce867a356251e70e5722a8180411a713a5b1b'),
    'busybox.sha256': (65, 'df4438fe139cc5ca2f2e1c2e30b0b5c531b81769547f821367832fc876cecf1a'),
    'k94-usbtest.dtb': (12157, '1c0ca50e989c921973518baf69a1906bcd699f3bfc6d69ad412d46de7545daf2'),
    'kernel.config': (203694, '73e1d1d5dc243192a600b98f7b675f32425660e3d457dce910cd320e229df801'),
    'serial-probe': (448904, '4898aa178e99d424bb4d9e9ca780cec4693a07dfc454f894d36607a24db50972'),
    'serial-probe-elf.txt': (966, 'be703a64a9dd8adf9120c215e69386d6b4bc4649e91c232f86520d08feaaea7c'),
    'zImage': (14127616, 'd4ea83b12f19e7f79215342473116ea7145bddd43ba14f2c775c7810bce5698a'),
    'zImage-dtb': (14139773, 'ee733b210bf3b6ebad94c6f7d04b966d30fdd2f53f29cd8980f62cf6b1c5c910'),
}
BASE = 0x80000000
KERNEL_OFFSET = 0x8000
STACK_TOP = 0x80007f00
LOADER_MAX = 0x6000

def require(ok, message):
    if not ok:
        raise ValueError(message)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def read_artifact(path):
    if path.is_dir():
        def read(name):
            p = path / name
            require(p.is_file() and not p.is_symlink() and p.stat().st_size == FILES[name][0], 'Taille/type incorrect: '+name)
            return p.read_bytes()
        result = {name: read(name) for name in FILES}
    else:
        require(path.stat().st_size == 28435435, 'Taille ZIP incorrecte')
        require(sha(path.read_bytes()) == ARCHIVE_SHA, 'SHA256 ZIP incorrect')
        with zipfile.ZipFile(path) as z:
            entries = z.infolist()
            require(len(entries) == len(FILES) and set(z.namelist()) == set(FILES), 'Contenu ZIP inattendu')
            require(all(i.file_size == FILES[i.filename][0] for i in entries), 'Taille ZIP interne incorrecte')
            result = {name: z.read(name) for name in FILES}
    for name, data in result.items():
        require((len(data), sha(data)) == FILES[name], 'Empreinte incorrecte: '+name)
    expected = {name: digest for name, (_, digest) in FILES.items() if name not in ('SHA256SUMS', 'serial-probe-elf.txt')}
    manifest = [line.split('  ') for line in result['SHA256SUMS'].decode('ascii').splitlines()]
    require(len(manifest) == len(expected) and {n: h for h, n in manifest} == expected, 'Manifest incoherent')
    require(result['build-version.txt'] == f'IPAD2-LINUX-USB-001\nsource={RUN_COMMIT}\n'.encode(), 'Version inattendue')
    require(result['build-sources.txt'] == ''.join(f'{k}={v}\n' for k,v in SOURCES.items()).encode(), 'Sources inattendues')
    return result

def root_props(dtb):
    require(len(dtb) >= 40, 'DTB tronque')
    magic,total,off,strings,_,version,_,_,strings_size,struct_size = struct.unpack_from('>10I',dtb)
    require(magic == 0xd00dfeed and total == len(dtb) and version == 17, 'Entete DTB invalide')
    end = off + struct_size
    require(40 <= off <= end <= strings <= strings+strings_size <= total, 'Sections DTB invalides')
    table = dtb[strings:strings+strings_size]
    require(dtb[off:off+8] == b'\x00\x00\x00\x01\x00\x00\x00\x00', 'Racine DTB invalide')
    pos = off+8
    props = {}
    while pos+4 <= end:
        token, = struct.unpack_from('>I',dtb,pos); pos += 4
        if token in (1,2):
            return props
        if token == 4:
            continue
        require(token == 3 and pos+8 <= end, 'Propriete DTB invalide')
        length,nameoff = struct.unpack_from('>II',dtb,pos); pos += 8
        require(nameoff < len(table) and pos+length <= end, 'Propriete DTB hors limites')
        name_end = table.find(b'\x00',nameoff)
        require(name_end >= 0, 'Nom DTB invalide')
        name = table[nameoff:name_end].decode('ascii')
        require(name not in props, 'Propriete DTB dupliquee')
        props[name] = dtb[pos:pos+length]
        pos += (length+3)&~3
    raise ValueError('Racine DTB incomplete')

def layout(files):
    z, dtb, combined = (files[name] for name in ('zImage','k94-usbtest.dtb','zImage-dtb'))
    require(len(z)>=48 and struct.unpack_from('<III',z,0x24)==(0x016f2818,0,len(z)), 'Entete ARM zImage invalide')
    props = root_props(dtb)
    require(props.get('compatible',b'').split(b'\x00')[0]==b'apple,k94ap', 'Mauvais modele DTB')
    require(b'iPad2,2' in props.get('model',b''), 'Modele K94 absent')
    padded = (len(z)+3)&~3
    require(combined==z+bytes(padded-len(z))+dtb, 'Assemblage zImage/DTB invalide')
    require(KERNEL_OFFSET + len(combined) < 64*1024*1024, 'Bundle hors limite de staging')
    return {'base': BASE, 'kernel_phys':BASE+KERNEL_OFFSET, 'dtb_phys': BASE+KERNEL_OFFSET+padded,
            'stack_top': STACK_TOP, 'loader_max_bytes': LOADER_MAX, 'zimage_bytes':len(z),
            'dtb_bytes':len(dtb), 'bundle_bytes':KERNEL_OFFSET+len(combined)}

def bundle(files, loader):
    require(0 < len(loader) <= LOADER_MAX and len(loader)%4 == 0, 'Chargeur trop grand/non aligne')
    info=layout(files)
    result=loader+bytes(KERNEL_OFFSET-len(loader))+files['zImage-dtb']
    require(len(result)==info['bundle_bytes'], 'Erreur de disposition')
    return result

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('artifact',type=Path,help='ZIP GitHub original ou dossier extrait du run001')
    p.add_argument('--header',type=Path,help='Creer un nouvel en-tete pour le chargeur')
    p.add_argument('--loader',type=Path,help='Chargeur ARM brut issu du build de staging')
    p.add_argument('--output',type=Path,help='Creer un nouveau bundle RAM experimental')
    a=p.parse_args()
    try:
        require(bool(a.loader)==bool(a.output), '--loader et --output ensemble uniquement')
        require(not a.header or not a.output, 'Une operation a la fois')
        files=read_artifact(a.artifact); info=layout(files)
        if a.header:
            with a.header.open('x') as out:
                out.write(f'#define K94_DTB_PHYS 0x{info["dtb_phys"]:08x}\n')
        if a.loader:
            require(a.loader.stat().st_size<=LOADER_MAX,'Chargeur trop grand')
            raw=bundle(files,a.loader.read_bytes())
            with a.output.open('xb') as out:
                out.write(raw)
            info['bundle_sha256']=sha(raw)
        print(json.dumps(info,indent=2)); return 0
    except (OSError,ValueError,struct.error,zipfile.BadZipFile) as e:
        print(f'ERREUR: {e}',file=sys.stderr); return 2

if __name__=='__main__':
    sys.exit(main())
