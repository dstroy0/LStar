#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# coverage_suites.sh: the suites of test_matrix.json that need no device, each built with the counters of GCC and run.
# The counts merge into the .gcda that `harness.py cli coverage report` reads. It is for Linux, where cc is GCC.
#
#     utils/test/coverage_suites.sh [suite...]
#
# With no name it runs every suite of the list below. The suites but chain run at the same time, each in a folder of its
# own under build/harness. The log of a suite is build/coverage_suites/<suite>.log. Exit 0 where each suite passes and
# each stream of counts merges, and 1 where one does not.
set -u
TOP="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$TOP" || exit 1
PYTHON="$(command -v python3 || command -v python)"
SUITES=("$@")
[ "${#SUITES[@]}" -gt 0 ] ||
    SUITES=(krs_words krs_words_test cubin_safe vendor interface chain concept_product record_vhdl vhdl_construction_set
        monolith_emit monolith_forms monolith_scheduler sass_krs sass_lane_needs measuring_stick)
export ORIOR_COVERAGE=1
export ORIOR_GCOV_STREAMS="$TOP/build/coverage_streams"
export COMPILE_CACHE_DIR="$TOP/build/compile_cache"
LOGS="$TOP/build/coverage_suites"
mkdir -p "$LOGS"
rm -f "$LOGS/failed"

# one call of harness_unity.py on the counts of GCC, for this tree
counts() {
    "$PYTHON" -c 'import sys
sys.path[:0] = [sys.argv[1], sys.argv[1] + "/utils/test"]
import harness_unity
answer = getattr(harness_unity, sys.argv[2])(sys.argv[1])
sys.exit(answer if isinstance(answer, int) else 0)' "$TOP" "$1"
}
# the counts of an earlier run go, since they do not fit an object that this run builds again
counts gcc_coverage_cleared || exit 1

# one suite, by the script that the matrix gives it
suite_ran() {
    local name="$1" script began="$SECONDS" code
    script="$("$PYTHON" -I -c 'import json, sys; print(json.load(open(sys.argv[1]))["envs"][sys.argv[2]]["script"])' \
        utils/test/test_matrix.json "$name")" || return 1
    export BUILD_OUT="$TOP/build/harness/$name-coverage"
    export TMPDIR="$BUILD_OUT/tmp"
    mkdir -p "$TMPDIR"
    bash "$script" --host > "$LOGS/$name.log" 2>&1
    code="$?"
    # a suite that does not find its tools prints "not run:" and exits with 0
    if [ "$code" -ne 0 ] || grep -q "not run:" "$LOGS/$name.log"; then
        echo "$name" >> "$LOGS/failed"
        tail -n 25 "$LOGS/$name.log"
    fi
    echo "  $name: exit $code, $((SECONDS - began)) s"
}

# A check of chain measures a wait of a few milliseconds, and thus chain runs before the others and alone
OTHERS=()
for name in "${SUITES[@]}"; do
    if [ "$name" = chain ]; then
        suite_ran chain
    else
        OTHERS+=("$name")
    fi
done
for name in ${OTHERS[@]+"${OTHERS[@]}"}; do
    suite_ran "$name" &
done
wait
counts gcc_streams_merged || exit 1
if [ -f "$LOGS/failed" ]; then
    echo "coverage suites: not passed: $(tr '\n' ' ' < "$LOGS/failed")"
    exit 1
fi
echo "coverage suites: ${#SUITES[@]} passed"
