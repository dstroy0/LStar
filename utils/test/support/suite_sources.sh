# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# suite_sources.sh: suite_library.sh of export sources it. It adds the sources and the messages that a program with the
# protocol links to the library of the suites.
while IFS= read -r source; do
    SOURCES+=("$source")
done < <(find "$TOP/includes/program/command_line" "$TOP/includes/compute/learn" "$TOP/includes/develop" -name '*.c' | sort)
MMGR_LIBRARY_WORDS+=(-I "$TOP/includes" -I "$TOP/deps/tessera/includes")
SUITE_MESSAGES+=("$TOP/includes/program/command_line/messages")
