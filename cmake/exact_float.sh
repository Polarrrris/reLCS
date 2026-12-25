#!/bin/bash
# Stands in front of the compiler (CXX_COMPILER_LAUNCHER): the assembler text goes through pc/ps2float.sed, so that additions, divisions and roots have the last bits of the PS2 (pc/ps2float.S)
# First argument: the script in pc/, ps2float.sed (all) or ps2div.sed (without additions: half the time, no infinity and no NaN either)
D=$(cd "$(dirname "$0")/.." && pwd); S=$1; shift; set -o pipefail; A=(); O=; C=; M=
while [ $# -gt 0 ]; do case $1 in -o) O=$2; shift;; -c) C=1; A+=(-S);; -m32|-m64) M=$1; A+=("$1");; *) A+=("$1");; esac; shift; done
[ -n "$C" ] && [ -n "$O" ] || { echo "exact_float.sh: only for g++ -c -o"; exit 1; }
"${A[@]}" -o - | sed -E -f "$D/pc/$S" | "${A[0]}" $M -c -x assembler - -o "$O" || { rm -f "$O"; exit 1; }
