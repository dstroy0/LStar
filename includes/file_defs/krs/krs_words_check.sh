#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# krs_words_check.sh: builds krs_words_check (krs_words_check.c) into build/krs where its sources are newer, then runs it
# from the top of the tree. It checks the words of the k-files against the tables. Its exit is krs_words_check's.
#
#     includes/file_defs/krs/krs_words_check.sh
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../.." && pwd)"
source "$TOP/utils/tools/toolchain_where.sh"
source "$TOP/includes/build_sources.sh"
OUT="$TOP/build/krs"
mkdir -p "$OUT"
BINARY="$OUT/krs_words_check"
LNG="$TOP/deps/verto/src/lng"
SOURCES=("$HERE/krs_words_check.c" "$HERE/krs_words.c" "$LNG/lng.c" "${FILE_DEFS_FORMATS[@]}" "${EXACT_TYPES_PLATFORM_PROGRAM[@]}")
built="$BINARY"
[ -f "$built.exe" ] && built="$built.exe"
stale=0
[ -f "$built" ] || stale=1
for source in "${SOURCES[@]}" "$HERE/krs_words.h" "$LNG/lng.h" "$LNG/lng_internal.h" "$TOP/deps/base/includes/file_defs/klang/klang.h" \
    "$TOP/deps/base/includes/file_defs/kfile_lines/kfile_lines.h" "$TOP/deps/base/includes/file_defs/qry/writer/qry_member.h"; do
    [ "$source" -nt "$built" ] && stale=1
done
if [ "$stale" -eq 1 ]; then
    cc "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -std=c11 -O2 -Wall -Wextra -o "$BINARY" "${SOURCES[@]}" || { echo "  build failed: krs_words_check did not compile"; exit 2; }
fi
cd "$TOP" || exit 2
"$BINARY"
STATUS=$?
echo "  krs_words_check test exit $STATUS"
exit $STATUS
