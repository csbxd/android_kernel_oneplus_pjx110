#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
img="${1:?}"
name="${2:?}"
shift 2
vm=(-accel tcg -cpu max)
if [ "${KVM:-0}" = 1 ]; then vm=(-accel kvm -cpu host); fi
timeout 100 qemu-system-aarch64 -machine virt,gic-version=3 "${vm[@]}" -smp 4 -m 3072 -nodefaults -display none -serial stdio -no-reboot -initrd suite.cpio.gz -kernel "$img" -append "earlycon=pl011,0x9000000 console=ttyAMA0 nokaslr loglevel=8 panic=1 ramdisk_size=37748736 brd.rd_nr=1 $*" >"$name.log" 2>&1 || { tail -12 "$name.log"; exit 1; }
grep -E 'CASE |^\/sys|PASS |FAIL |SUITE RESULT|warning|WARNING:|Kernel panic|BUG:|Error|compression test|saved blocks|is_layered' "$name.log"|tail -32
grep -q 'SUITE RESULT 0' "$name.log"
! grep -E 'WARNING:|kernel BUG|Oops:|Kernel panic|Call trace:|UBSAN:' "$name.log"
