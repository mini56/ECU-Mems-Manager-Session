"""Read-only comparison of a trusted original ECU export and a fresh export."""
import argparse
import hashlib
import json
from pathlib import Path


def fingerprint(path):
    size = 0
    digest = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for chunk in iter(lambda: stream.read(65536), b''):
            size += len(chunk)
            digest.update(chunk)
    if not size:
        raise ValueError('Fichier vide : comparaison non concluante')
    return {'size_bytes': size, 'sha256': digest.hexdigest()}


def compare(original, readback):
    if Path(original).samefile(readback):
        raise ValueError('Deux fichiers distincts sont nécessaires')
    reference = fingerprint(original)
    observed = fingerprint(readback)
    return {'original': reference, 'readback': observed,
            'identical_exports': reference == observed}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('original', type=Path, help='Export original de confiance')
    parser.add_argument('readback', type=Path, help='Nouvel export lu dans le calculateur')
    args = parser.parse_args(argv)
    try:
        result = compare(args.original, args.readback)
    except (OSError, ValueError) as exc:
        print(json.dumps({'error': str(exc)}, ensure_ascii=False))
        return 2
    print(json.dumps(result, indent=2, ensure_ascii=False))
    return 0 if result['identical_exports'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
