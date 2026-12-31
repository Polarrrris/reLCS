#!/bin/bash
# ./format.sh           brings src and pc into the form that .clang-format describes
# ./format.sh --check   only says what does not have it
# Another version of clang-format can give another result: pip install clang-format==23.1.5
cd "$(dirname "$0")" || exit 1
V=23.1.5; F=${CLANG_FORMAT:-clang-format}
"$F" --version | grep -q " $V" || { echo "clang-format $V is needed (CLANG_FORMAT: its path)" >&2; exit 1; }
A=-i; [ "$1" = --check ] && A="--dry-run -Werror"
find src pc \( -name '*.cpp' -o -name '*.c' -o -name '*.h' \) -print0 | xargs -0 -n 20 -P 4 "$F" $A
