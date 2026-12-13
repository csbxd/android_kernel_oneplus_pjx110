#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
p=$(mktemp ./blank-fs.XXXXXXXX)
trap 'unlink "$p"' EXIT
truncate -s 36G "$p"
"${MKFS:-/sbin/make_f2fs}" -f -t 0 -R 0:0 -O "extra_attr,inode_checksum,compression,encrypt,verity,flexible_inline_xattr${1-,quota}" "$p" >mk.log 2>&1
python packdisk.py "$p"
truncate -s 0 "$p"
truncate -s 128M "$p"
"${MKFS:-/sbin/make_f2fs}" -f -t 0 -R 0:0 -O extra_attr,inode_checksum,encrypt,verity,quota "$p" >mk-small.log 2>&1
cp --sparse=always "$p" small
