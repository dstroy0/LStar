#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# krs_words_test.sh: krs_words_test (krs_words_test.c) built into build/krs and run. Its exit is the test's.
#
#     utils/test/includes/file_defs/krs/krs_words_test.sh
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../../.." && pwd)"
source "$TOP/utils/tools/toolchain_where.sh"
source "$TOP/includes/build_sources.sh"
OUT="$TOP/build/krs"
mkdir -p "$OUT"
cc "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -std=c11 -O2 -Wall -Wextra -o "$OUT/krs_words_test" \
    "$HERE/krs_words_test.c" "$TOP/includes/file_defs/krs/krs_words.c" "$TOP/deps/verto/src/lng/lng.c" "${FILE_DEFS_FORMATS[@]}" \
    "${EXACT_TYPES_PLATFORM_PROGRAM[@]}" || { echo "  build failed: krs_words_test did not compile"; exit 2; }
# the test writes the lines of a .ksc into the file that it gets, and reads them back
"$OUT/krs_words_test" "$OUT/krs_words_test.ksc"
STATUS=$?
echo "  krs_words_test exit $STATUS"
exit $STATUS
