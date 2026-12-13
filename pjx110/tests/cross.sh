#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
stock=${1:?}
port=${2:?}
out=${3:?}
mkdir -p "$out"
p=$(mktemp ./interop.XXXXXXXX)
trap 'unlink "$p"' EXIT
truncate -s 36G "$p"
python - "$p" <<'PY'
import os,sys,struct
from pathlib import Path
d=open('disk','rb')
p=Path(sys.argv[1])
assert p.name.startswith('interop.') and p.is_file()and not p.is_symlink()
with p.open('r+b')as f:
 while pos:=d.read(8):
  offset,=struct.unpack('<Q',pos);buf=bytearray(d.read(4096));assert len(buf)==4096
  if offset<8192:
   assert struct.unpack_from('<I',buf,1024+2180)[0]==0x24e9
   struct.pack_into('<I',buf,1024+2180,0xa00024e9)
  f.seek(offset);f.write(buf)
PY
vm=(-accel tcg -cpu max)
if [ "${KVM:-0}" = 1 ]; then vm=(-accel kvm -cpu host);fi
for stage in 1 2 3; do
 img=$stock
 if [ "$stage" = 2 ]; then img=$port; fi
 log=$out/cross-$stage.log
 timeout 90 qemu-system-aarch64 -machine virt,gic-version=3 "${vm[@]}" -smp 4 -m 3G -nodefaults -display none -serial stdio -no-reboot -initrd suite.cpio.gz -kernel "$img" -drive "file=$p,format=raw,if=none,id=nv1" -device nvme,drive=nv1,serial=F2FS-TEST -append "earlycon=pl011,0x9000000 console=ttyAMA0 loglevel=8 panic=1 cross=$stage" >"$log" 2>&1
 grep -E '^FAIL|^PASS|^CROSS|SUITE RESULT|^/sys/|^saved blocks|WARNING:|Oops:|Kernel panic' "$log"
 grep -q 'SUITE RESULT 0' "$log"
 grep -q "PASS cross-boot stage $stage" "$log"
 if grep -qE 'WARNING:|Oops:|Kernel panic|Call trace:' "$log";then exit 1;fi
done
