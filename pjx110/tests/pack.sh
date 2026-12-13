#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p root/{dev,mnt,proc,sys}
gcc -O2 -static -Wall -Wextra -Wno-unused-parameter -D__user= -iquote ../../include/uapi/linux -o root/init suite.c
cp --sparse=always disk small root/
(cd root; find . |LC_ALL=C sort|cpio -o --quiet -H newc|gzip -1 > ../suite.cpio.gz)
