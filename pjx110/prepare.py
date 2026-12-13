#!/usr/bin/env python3
"""Materialize an exact common tree with its sibling vendor directory."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess as sp
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
REVS = json.loads((HERE / 'revisions.json').read_text())


def git(*args, data=None):
    return sp.check_output(['git', '-C', str(ROOT), *args], input=data)


def oid(ref):
    return git('rev-parse', '--verify', '--end-of-options', ref).decode().strip()


def common_tree(rev):
    # Leave the original upstream README.md intact. Strip only our two
    # project-specific top-level directories from the maintenance branch.
    lines = git('ls-tree', '-z', rev).split(b'\0')
    keep = [x for x in lines if x and x.split(b'\t', 1)[1] not in (b'.github', b'pjx110')]
    return git('mktree', '-z', data=b'\0'.join(keep) + b'\0').decode().strip()


def export(tree, dest):
    dest.mkdir(parents=True, exist_ok=False)
    with sp.Popen(['git', '-C', str(ROOT), 'archive', '--format=tar', tree],
                  stdout=sp.PIPE) as proc:
        sp.run(['tar', '-xf', '-', '-C', dest], stdin=proc.stdout, check=True)
        if proc.wait():
            raise SystemExit('git archive failed')


def require(actual, expected, label):
    if actual != expected:
        raise SystemExit(f'{label}: got {actual}, expected {expected}')


def verify_refs():
    for pair in REVS['references']:
        require(oid(pair['gki']+'^{tree}'), pair['gki_tree'], 'GKI tree')
        require(oid(pair['oki_import']+'^{tree}'), pair['oki_tree'], 'OnePlus tree')
        require(oid(pair['oki_import']+'^'), pair['gki'], 'OnePlus base')
        print(pair['version'], pair['gki'], '->', pair['oki_import'])
    require(oid(REVS['gki']+'^{tree}'), REVS['gki_tree'], 'GKI tree')
    require(oid(REVS['platform_commit']+'^'), REVS['gki'], 'platform base')
    require(oid(REVS['platform_commit']+'^{tree}'), REVS['platform_tree'], 'platform tree')
    for entry in REVS['releases']:
        require(oid(entry['oki_commit']+'^'), REVS['platform_commit'], 'OKI parent')
        require(oid(entry['oki_commit']+'^{tree}'), entry['oki_tree'], 'OKI tree')
        print(entry['release'], REVS['gki'], '->', entry['oki_commit'])


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('directory', nargs='?', type=Path)
    ap.add_argument('--ref', default='HEAD', help='committed revision to export')
    ap.add_argument('--verify-refs', action='store_true', help='check the full set of recorded GKI/OKI parents')
    ap.add_argument('--check', action='store_true', help='require the exact reviewed build-7 input trees')
    args = ap.parse_args()
    if args.verify_refs:
        verify_refs()
    if not (args.directory or args.check or args.verify_refs):
        ap.error('specify an output directory or a check')
    rev = oid(args.ref+'^{commit}')
    common = common_tree(rev)
    vendor = oid('HEAD:pjx110/vendor')
    entry = next((x for x in REVS['releases'] if x['oki_tree'] == common), None)
    if args.check:
        require(common, REVS['releases'][-1]['oki_tree'], 'build-7 common')
        require(vendor, REVS['vendor_tree'], 'verified vendor')
    print('commit', rev, 'common', common, 'vendor', vendor)
    if not args.directory:
        return
    out = args.directory.resolve()
    if out.exists() or out == ROOT or ROOT in out.parents:
        ap.error('use a new directory outside the checkout')
    out.mkdir(parents=True)
    export(common, out/'kernel_platform/common')
    export(vendor, out/'vendor')
    export(oid('HEAD:pjx110/config'), out/'config')
    (out/'source').symlink_to('kernel_platform/common')
    if entry and entry['build'] == 7:
        for line in (out/'config/f2fs.sha256').read_text().splitlines():
            wanted, name = line.split()
            require(hashlib.sha256((out/'source'/name).read_bytes()).hexdigest(), wanted, name)
    for path in (out/'source/drivers/soc/oplus').iterdir():
        if path.is_symlink() and not path.exists():
            raise SystemExit(f'Unresolved vendor link: {path}')
    for name in ('kernel/oplus_cpu', 'kernel/locking/oplus_locking.c',
                 'kernel/locking/sa_common_struct.h', 'kernel/locking/locking_main.h'):
        if not (out/'source'/name).exists():
            raise SystemExit(f'Missing platform input: {name}')
    (out/'input.json').write_text(json.dumps({'revision': rev, 'common': common,
        'vendor': vendor, 'release': entry}, indent=2)+'\n')
    print('source prepared', out)


if __name__ == '__main__':
    main()
