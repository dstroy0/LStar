# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# build_sources.sh, sourced by a build script. It takes the lists of base and of tessera from deps. It adds the
# k-formats of base and the include folders of LStar to them. exact_types.sh of base tells what each list is for.
#
#     source includes/build_sources.sh
if [ -z "${LSTAR_BUILD_TOP:-}" ]; then
    LSTAR_BUILD_TOP="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
    # the objects go into the build folder of LStar, and the cache of the objects follows its headers
    SHARED_OBJECTS_TOP="$LSTAR_BUILD_TOP"
    FILE_DEFS_OWN=("$LSTAR_BUILD_TOP/deps/base/includes/file_defs/kfile_lines/kfile_lines.c"
        "$LSTAR_BUILD_TOP"/deps/base/includes/file_defs/{ksc/ksc,krf/krf}.c
        "$LSTAR_BUILD_TOP"/deps/base/includes/file_defs/kqr/kqr_record/*.c "$LSTAR_BUILD_TOP/includes/file_defs/kdm/kdm.c")
    # the headers of a dep by their path under its includes
    FILE_DEFS_OWN_FOLDERS=(-I "$LSTAR_BUILD_TOP/includes" -I "$LSTAR_BUILD_TOP/src/cu"
        -I "$LSTAR_BUILD_TOP/deps/verto/includes"
        -I "$LSTAR_BUILD_TOP/deps/orior/includes" -I "$LSTAR_BUILD_TOP/deps/orior/src/cu" -I "$LSTAR_BUILD_TOP"
        -I "$LSTAR_BUILD_TOP/deps/arto/includes" -I "$LSTAR_BUILD_TOP/deps/tessera/includes")
    source "$LSTAR_BUILD_TOP/deps/base/includes/base/exact_types/exact_types.sh"
    # A plain link drops each function that no other function calls, and the counters of a coverage build keep it. The
    # sources that such a function calls are not in the list of the link. Thus the link of a coverage build leaves each
    # of those names at address 0. The plain link of the same program finds each name
    if [ -n "${ORIOR_COVERAGE:-}" ] && [ "$(uname -s)" = Linux ]; then
        EXACT_TYPES_LIBRARIES+=(-Wl,--unresolved-symbols=ignore-all)
    fi
    source "$LSTAR_BUILD_TOP/deps/tessera/includes/compute/tessera/tessera_sources.sh"
    # the probe of the lstar interface: its fault rule, over the programs of the platform
    PLATFORM_PROBE=("$LSTAR_BUILD_TOP"/includes/platform/{windows/windows_probe,posix/posix_probe}.c "${PLATFORM_PROGRAMS[@]}")
fi
