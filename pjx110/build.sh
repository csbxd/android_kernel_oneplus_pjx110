#!/usr/bin/env bash
set -euo pipefail
umask 022
here=$(cd "$(dirname "$0")" && pwd)
out=$(realpath -m "${1:?Usage: TC=/path/to/prebuilts bash pjx110/build.sh NEW_DIRECTORY [git-ref]}")
ref=${2:-HEAD}
tc=$(realpath "${TC:?Set TC to the Android kernel prebuilts directory}")
clang="$tc/clang/host/linux-x86/clang-r487747c/bin"
export PAHOLE="$tc/kernel-build-tools/linux-x86/bin/pahole"
test -x "$clang/clang" && test -x "$PAHOLE" || { echo "Missing Clang r487747c or pahole" >&2; exit 2; }
export PATH="$clang:$PATH"
python3 "$here/prepare.py" "$out" --ref "$ref"
cd "$out"
export TMPDIR="$PWD/tmp"
mkdir -p "$TMPDIR" out
export ARCH=arm64 LLVM=1 LLVM_IAS=1 CROSS_COMPILE=aarch64-linux-gnu
export KBUILD_BUILD_USER=${KBUILD_BUILD_USER:-builder} KBUILD_BUILD_HOST=${KBUILD_BUILD_HOST:-pjx110}
export KBUILD_BUILD_VERSION=${KBUILD_BUILD_VERSION:-$(python3 -c 'import json; print((json.load(open("input.json"))["release"] or {}).get("build", 1))')}
export LOCALVERSION=${LOCALVERSION:-$(python3 -c 'import json; print((json.load(open("input.json"))["release"] or {}).get("release", "6.1.194-android14-11-o-ds-dev").removeprefix("6.1.194"))')}
export KCFLAGS=-D__ANDROID_COMMON_KERNEL__
cp config/cert-2010d00.pem source/certs/pjx110.pem
cp config/stock.config out/.config
while IFS='=' read -r key value; do
    [[ $value == y ]] || exit 2
    source/scripts/config --file out/.config -e "$key"
done < config/ds.config
source/scripts/config --file out/.config --set-str UNUSED_KSYMS_WHITELIST "$PWD/config/stock.exports" --set-str SYSTEM_TRUSTED_KEYS "certs/pjx110.pem"
opt=(-C kernel_platform/common O="$PWD/out" -j"${JOBS:-24}" HOSTCC=gcc HOSTCXX=g++ PAHOLE="$PAHOLE")
make "${opt[@]}" olddefconfig
source/scripts/diffconfig config/stock.config out/.config >config.diff
if grep -Fxvf out/.config config/ds.config; then exit 1; fi
make "${opt[@]}" Image
(cd config && python3 "$here/compare.py" ../out/vmlinux.symvers)
sha256sum out/arch/arm64/boot/Image out/vmlinux.symvers out/.config >SHA256SUMS
cat SHA256SUMS
