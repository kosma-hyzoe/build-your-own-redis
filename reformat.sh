#!/bin/bash

help() {
    echo -e "Usage: ./reformat.sh [OPTION]..."
    echo -e "\t[(-h)elp] [(-p)re-commit (staged files only)]"
    echo -e "\tCLANG_FORMAT_VERSION=<ver> (default: clang-format-22)"
}

while getopts "hp" flag; do
    case "$flag" in
        h) help; exit 0;;
        p) P=1;;
        *) help >/dev/stderr; exit 1;;
    esac
done
shift $((OPTIND - 1))

cf="${CLANG_FORMAT_VERSION:-22}"
[[ "$cf" != clang-format* ]] && cf="clang-format-$cf"

if [ "$P" ]; then
    mapfile -t files < <(git diff --cached --name-only --diff-filter=ACMR -- '*.cpp' '*.hpp' '*.cc' '*.hh' '*.c' '*.h')
else
    mapfile -t files < <(find src -type f \( -name '*.cpp' -o -name '*.hpp' -o -name '*.cc' -o -name '*.hh' -o -name '*.c' -o -name '*.h' \))
fi

[ "${#files[@]}" -eq 0 ] && exit 0
"$cf" -i --style=file "${files[@]}"
