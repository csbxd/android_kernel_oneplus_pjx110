#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
image=${1:?path to candidate Image relative to tests/}
control=${2:?path to existing Image relative to tests/}
output=${3:?new results directory}
mkdir "$output"
sha256sum "$image" "$control" suite.cpio.gz >"$output/inputs.sha256"
run_one(){
  local name="$1";shift
  if ! bash run.sh "$image" "$output/$name" "$@" >"$output/$name.short" 2>&1;then
    grep -E 'FAIL|panic -|BUG:|WARNING: |Oops:|^SUITE' "$output/$name.log" |head -8 || :
    echo "FAILED $name"
    return 1
  fi
  echo "OK $name"
}
fails=0
run_one small small=1 || ((++fails))
for layout in 0 1; do
 for n in 2 3 4 5 6 7 8; do
  for mixed in 0 1; do
   extra=()
   if (( mixed==1 && n<8 )); then extra+=('partial=1'); fi
   run_one "input$layout-log$n-mix$mixed" input=$layout clog=$n mixed=$mixed "${extra[@]}" || ((++fails))
  done
 done
done
run_one generic plain=1 input=1 clog=2 || ((++fails))
for pair in from6 native7; do
 a=$control
 if [[ $pair = native7 ]];then a=$image;fi
 if bash cross.sh "$a" "$image" "$output/$pair" >"$output/$pair.short" 2>&1;then echo "OK $pair";else echo "FAILED $pair";((++fails));fi
done
echo "failures $fails"
test "$fails" = 0
