#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# Builds the interface (compiler/interface) and its PTX probe. The probe writes its kernels from ptx.krs through the
# ruleset reader of the code generator (compiler/codegen). The script then runs the PTX test of the interface. It has
# the membership queries and the illegal operations, and each question runs as a process of its own
set -u

TEST="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_CU="$TEST"
TOP="$(cd "$TEST/../../../../../.." && pwd)"
INTERFACE="$TOP/src/cu/transpiler/lstar/interface"
CODEGEN="$TOP/deps/orior/src/cu/transpiler/rmc"
CODEGEN_CU="$TOP/deps/orior/src/cu/transpiler/rmc"
CODEGEN_CU_2="$TOP/deps/base/includes/text/parsers"
source "$TOP/utils/maint/engine/build_stamp.sh"
source "$TOP/utils/tools/toolchain_where.sh"
source "$TOP/includes/build_sources.sh"
build_stamp interface_ptx_test

HOST_FLAGS=()
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        BINARY="$OUT/interface_ptx_test.exe"
        PROBE="$OUT/interface_ptx_probe.exe"
        EXTENSION=obj
        MSVC_BIN="$(toolchain_folder msvc cl)"
        if [ -z "$MSVC_BIN" ]; then
            echo "  no host compiler nvcc accepts on this platform was found."
            exit 1
        fi
        HOST_FLAGS=(-ccbin "$MSVC_BIN" -Xcompiler /Zc:preprocessor)
        ;;
    *)
        BINARY="$OUT/interface_ptx_test"
        PROBE="$OUT/interface_ptx_probe"
        EXTENSION=o
        HOST_FLAGS=(-Xcompiler -fPIC)
        ;;
esac

ARCHES="${*:-}"
if [ -z "$ARCHES" ]; then
    CAP="$(nvidia-smi --query-gpu=compute_cap --format=csv,noheader 2>/dev/null | head -1 | tr -d ' .')"
    ARCHES="sm_${CAP:-86}"
fi
GENCODE=()
for one in $ARCHES; do
    GENCODE+=(-gencode "arch=compute_${one#sm_},code=${one}")
done

INCLUDES=(-I "$TOP/deps/orior/src/cu/engine" -I "$INTERFACE" "${FILE_DEFS_MMGR_FLAGS[@]}")
rm -f "$BINARY" "$PROBE"
# the test and the probe are programs of the platform, and link MMgr's line with the platform
# (exact_types_platform_link)
source "$TOP/includes/build_sources.sh"
exact_types_device_platform_link || exit 1
OBJECTS=()
# the interface compares and copies through MMgr, whose line comes in PLATFORM_LINK
for source in "$INTERFACE/lstar_interface.c" "${PLATFORM_PROBE[@]}" "$INTERFACE/interface_names.c" "$TEST/interface_ptx_test.c"; do
    object="$OUT/$(basename "$source" .c).$EXTENSION"
    rm -f "$object"
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*)
            nvcc "${PLATFORM_LINUX_NVCC_WORDS[@]+"${PLATFORM_LINUX_NVCC_WORDS[@]}"}" "${HOST_FLAGS[@]}" "${FILE_DEFS_LTO_NVCC[@]}" -Xcompiler "/std:c11 /O2" "${INCLUDES[@]}" -c "$source" -o "$object" ;;
        *)
            cc "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -std=c11 -O2 "${INCLUDES[@]}" -c "$source" -o "$object" ;;
    esac
    [ -f "$object" ] || { echo "  build failed: $(basename "$source") did not compile"; exit 1; }
    OBJECTS+=("$object")
done
TOOL_OBJECTS=("${OBJECTS[@]:0:${#OBJECTS[@]}-1}")
EXACT_TYPES_PROGRAM_FLAGS=()
EXACT_TYPES_DRIVER=1 exact_types_split_link "$BINARY" "${OBJECTS[@]}" "${PLATFORM_LINK[@]}"
[ -f "$BINARY" ] || { echo "  build failed: the interface's PTX test did not link"; exit 1; }
# The probe reads rulesets and writes forms. The record machine runs the code generator's assembly printer
# (asm_printer_*.cu) and the code generator on the device (codegen*.cu). The probe does not link the record machine
CODEGEN_SOURCES=()
for source in "$CODEGEN_CU"/*.cu "$TOP/deps/base/includes/file_defs/krs/ruleset_flat"/*.cu; do
    case "$(basename "$source")" in
        asm_printer_*.cu|codegen*.cu) ;;
        *) CODEGEN_SOURCES+=("$source") ;;
    esac
done
# the formats, as C: the ruleset reader reads a ruleset's .ksc as the run stores it (qry_member.h)
FORMAT_OBJECTS=()
for source in "${FILE_DEFS_FORMATS[@]}"; do
    object="$OUT/$(basename "$source" .c)_probe.$EXTENSION"
    rm -f "$object"
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*)
            nvcc "${PLATFORM_LINUX_NVCC_WORDS[@]+"${PLATFORM_LINUX_NVCC_WORDS[@]}"}" "${HOST_FLAGS[@]}" "${FILE_DEFS_LTO_NVCC[@]}" -Xcompiler "/std:c11 /O2 /experimental:c11atomics" "${FILE_DEFS_MMGR_FLAGS[@]}" -c "$source" \
                -o "$object" ;;
        *)
            cc "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -std=c11 -O2 "${FILE_DEFS_MMGR_FLAGS[@]}" -c "$source" -o "$object" ;;
    esac
    [ -f "$object" ] || { echo "  build failed: $(basename "$source") did not compile"; exit 1; }
    FORMAT_OBJECTS+=("$object")
done
EXACT_TYPES_PROGRAM_FLAGS=(-I "$TOP/deps/orior/src/cu/engine" -I "$TOP/deps/orior/src/cu/engine" "${FILE_DEFS_MMGR_FLAGS[@]}")
EXACT_TYPES_DRIVER=1 exact_types_split_link "$PROBE" "$TEST_CU"/interface_ptx_probe_{questions,runs,main}.cu "$TEST_CU/ptx_target.cu" "${CODEGEN_SOURCES[@]}" "${TOOL_OBJECTS[@]}" "${FORMAT_OBJECTS[@]}" "${PLATFORM_LINK[@]}"
[ -f "$PROBE" ] || { echo "  build failed: the PTX probe did not build"; exit 1; }

# The probe assembles its kernels with ptxas in a process of its own, and it links no library of the toolkit. The
# compiler nvcc gives the header of PTX for each architecture from an empty kernel. The files are in the folder that
# INTERFACE_PTX_WORK names
type -P ptxas > /dev/null || export PATH="$PATH:$(toolchain_folder cuda ptxas)"
export INTERFACE_PTX_WORK="$OUT/ptx_work"
mkdir -p "$INTERFACE_PTX_WORK"
printf 'extern "C" __global__ void interface_header(void)\n{\n}\n' > "$INTERFACE_PTX_WORK/header.cu"
for one in $ARCHES; do
    nvcc "${HOST_FLAGS[@]}" -ptx -arch="$one" -o "$INTERFACE_PTX_WORK/header_${one#sm_}.ptx" "$INTERFACE_PTX_WORK/header.cu" ||
        { echo "  build failed: nvcc gave no header of PTX for $one"; exit 1; }
done
command -v cygpath > /dev/null && INTERFACE_PTX_WORK="$(cygpath -m "$INTERFACE_PTX_WORK")"

mkdir -p "$OUT/probes" "$OUT/probes_flagless"
"$BINARY" "$PROBE" "$OUT/probes"
STATUS=$?
echo "  interface ptx test exit $STATUS"

# Again, in a ruleset whose carry chains and product are constructs of more basic forms. No instruction of it sets or
# reads the condition code (deps/orior/utils/test/src/cu/transpiler/rmc/rulesets/flagless)
FLAGLESS="$TEST/../../../../../../deps/orior/utils/test/src/cu/transpiler/rmc/rulesets/flagless"
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) FLAGLESS="$(cygpath -m "$FLAGLESS")" ;;
    *) ;;
esac
CYCLE_RULESETS="$FLAGLESS" "$BINARY" "$PROBE" "$OUT/probes_flagless"
FLAGLESS_STATUS=$?
echo "  interface ptx test in the flagless ruleset exit $FLAGLESS_STATUS"
[ "$FLAGLESS_STATUS" -eq 0 ] || STATUS=1
exit "$STATUS"
