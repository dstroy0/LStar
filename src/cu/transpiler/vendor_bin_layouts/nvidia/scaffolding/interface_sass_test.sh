#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# Builds the interface (compiler/interface), its PTX probe and its SASS probe, then runs the SASS probe.
#
# The PTX probe assembles the kernel of each membership question into a cubin. That kernel comes from ptx.krs.
# nvdisasm lists each cubin, which gives the machine code of each form. The probe turns over each of the 128 bits of
# each operation one at a time and decodes it, which gives its fields.
#
# The SASS probe runs in one query run, query<n>-<datetime>.qry in the qry folder of the build (qry_run.sh). Its
# writer writes each machine file that it learns in its place.
#
# The queries go in the kernel of the container that the part accepted (elf64_nvidia.tsv), and the gate (cubin_safe)
# knows each of its places. The gate blocks a kernel of the toolkit where sm_86.khw has no form for a place. Such a
# kernel is no check.
#
# The carrier is a job of the tessera daemon. Where a Linux has no such daemon, the run starts one of its own. Its
# endpoint and its state are in the folder of the run. That daemon knows no job of another daemon. Thus no other
# program can use the part during such a run.
set -u

TEST="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_CU="$TEST"
TOP="$(cd "$TEST/../../../../../.." && pwd)"
source "$TOP/utils/tools/toolchain_where.sh"
source "$TOP/includes/build_sources.sh"
INTERFACE="$TOP/src/cu/transpiler/lstar/interface"
CODEGEN="$TOP/deps/orior/src/cu/transpiler/rmc"
CODEGEN_CU="$TOP/deps/orior/src/cu/transpiler/rmc"
CODEGEN_CU_2="$TOP/deps/base/includes/text/parsers"
CUBIN="$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/scaffolding"
source "$TOP/utils/maint/engine/build_stamp.sh"
build_stamp interface_sass_test

type -P nvdisasm > /dev/null || { echo "  no nvdisasm on the PATH: the CUDA toolkit's disassembler is the oracle"; exit 1; }
type -P cuobjdump > /dev/null || { echo "  no cuobjdump on the PATH: the CUDA toolkit reads the cubin's ELF"; exit 1; }

HOST_FLAGS=()
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        BINARY="$OUT/interface_sass_probe.exe"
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
        BINARY="$OUT/interface_sass_probe"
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

INCLUDES=(-I "$TOP/deps/orior/src/cu/engine" -I "$INTERFACE" -I "$CUBIN" "${FILE_DEFS_MMGR_FLAGS[@]}")
rm -f "$BINARY" "$PROBE"
OBJECTS=()
# the formats' objects, which the PTX probe links too: its ruleset reader reads a ruleset's .ksc as the run stores it
# (qry_member.h). The probe is a program of the platform, and links MMgr's line with the platform
# (exact_types_platform_link)
source "$TOP/includes/build_sources.sh"
exact_types_device_platform_link || exit 1
declare -A FORMAT_SOURCE=()
for source in "${FILE_DEFS_FORMATS[@]}"; do
    FORMAT_SOURCE["$source"]=1
done
FORMAT_OBJECTS=()
# the interface that runs a tool, which the PTX probe links too
TOOL_OBJECTS=()
for source in "$INTERFACE/lstar_interface.c" "${PLATFORM_PROBE[@]}" "$INTERFACE/interface_names.c" "$TOP"/src/cu/transpiler/vendor_bin_layouts/nvidia/sass_machine/*.c "${FILE_DEFS_FORMATS[@]}" \
              "$TOP"/src/cu/transpiler/vendor_bin_layouts/nvidia/sass_assemble/*.c "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/cubin_write.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/container_write.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/container_pattern.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/container_layout.c" "$TOP"/src/cu/transpiler/vendor_bin_layouts/nvidia/cubin_safe/*.c "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/tables/nvidia_read.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/tables/choices.c" "$TEST/interface_sass_probe_main.c" "$TEST/interface_sass_probe_machine.c" \
              "$TEST"/interface_sass_probe_query/*.c "$TEST/interface_sass_probe_class.c" "$TEST/interface_sass_probe_cubin.c" \
              "$TEST/interface_sass_probe_read.c" "$TEST/interface_sass_probe_check.c" \
              "$TOP"/src/cu/transpiler/lstar/protocol/teacher/run_channel/*.c "$TOP"/src/cu/transpiler/lstar/protocol/overseer/*.c \
              "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/tables/nvidia_print.c"; do
    object="$OUT/$(printf '%s' "${source#"$TOP"/}" | tr '/' '_')"
    object="${object%.c}.$EXTENSION"
    rm -f "$object"
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*)
            nvcc "${PLATFORM_LINUX_NVCC_WORDS[@]+"${PLATFORM_LINUX_NVCC_WORDS[@]}"}" "${HOST_FLAGS[@]}" "${FILE_DEFS_LTO_NVCC[@]}" -Xcompiler "/std:c11 /O2 /experimental:c11atomics" "${INCLUDES[@]}" -c "$source" -o "$object" ;;
        *)
            cc "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -std=c11 -O2 "${INCLUDES[@]}" -c "$source" -o "$object" ;;
    esac
    [ -f "$object" ] || { echo "  build failed: $(basename "$source") did not compile"; exit 1; }
    OBJECTS+=("$object")
    [ -n "${FORMAT_SOURCE[$source]:-}" ] && FORMAT_OBJECTS+=("$object")
    case "$source" in
        "$INTERFACE"/* | */windows_probe.c | */posix_probe.c | */platform_*_programs.c) TOOL_OBJECTS+=("$object") ;;
        *) ;;
    esac
done
# the SASS probe is a program of the platform too, and takes MMgr's line with the platform from PLATFORM_LINK
EXACT_TYPES_PROGRAM_FLAGS=()
EXACT_TYPES_DRIVER=1 exact_types_split_link "$BINARY" "${OBJECTS[@]}" "${PLATFORM_LINK[@]}"
[ -f "$BINARY" ] || { echo "  build failed: the interface's SASS probe did not link"; exit 1; }
# The probe reads rulesets and writes forms. The record machine runs the code generator's assembly printer
# (asm_printer_*.cu) and the code generator on the device (codegen*.cu). The probe does not link the record machine
CODEGEN_SOURCES=()
for source in "$CODEGEN_CU"/*.cu "$TOP/deps/base/includes/file_defs/krs/ruleset_flat"/*.cu; do
    case "$(basename "$source")" in
        asm_printer_*.cu|codegen*.cu) ;;
        *) CODEGEN_SOURCES+=("$source") ;;
    esac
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

# The carrier of the run channel and the cross of its airlock, from the sources that includes/develop/tools/tools.c names for
# them. The carrier is a program of the device. The cross is a program of the host, and the vendor reads through it each
# code before the part gets it
NVIDIA="$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia"
LAYOUTS="$TOP/src/cu/transpiler/vendor_bin_layouts"
TESSERA="$TOP/deps/tessera/includes/compute/tessera"
# The daemon of the run, where the system has none. A header of the run names its endpoint to the client and to the
# daemon. The client asks that the user alone writes the folder of the endpoint and the folder above it
RUN_ENDPOINT=""
ENDPOINT_WORDS=()
if [ "$(uname -s)" = Linux ] && [ ! -S /run/tessera/tessera.sock ]; then
    RUN_ENDPOINT="$OUT/runtime/tessera/tessera.sock"
    # the address of a local socket has room for 107 bytes
    [ "${#RUN_ENDPOINT}" -le 107 ] || { echo "  the path of the endpoint is longer than 107 bytes: $RUN_ENDPOINT"; exit 1; }
    printf '#define TESSERA_ENDPOINT "%s"\n' "$RUN_ENDPOINT" > "$OUT/tessera_test_endpoint.h"
    ENDPOINT_WORDS=(-DTESSERA_TEST_ENDPOINT -I "$OUT")
fi
EXACT_TYPES_PROGRAM_FLAGS=("${FILE_DEFS_MMGR_FLAGS[@]}" -I "$TOP/deps/base/includes/codecs/obsignatio"
    "${ENDPOINT_WORDS[@]+"${ENDPOINT_WORDS[@]}"}")
EXACT_TYPES_DRIVER=1 exact_types_device_program "$OUT/orior_cubin_run" "$NVIDIA/cubin_run.c" "$NVIDIA"/cubin_run/*.c \
    "$TOP/includes/platform/windows/windows_mmio_read.c" "$TOP/includes/platform/windows/windows_driver_events.c" \
    "$TOP/includes/platform/posix/linux/linux_mmio_read.c" "$TOP/includes/platform/posix/posix_driver_events.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/cubin_safe"/*.c "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/tables/nvidia_read.c" \
    "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/tables/choices.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/cubin_write.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/container_write.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/container_pattern.c" \
    "$TOP/src/cu/transpiler/vendor_bin_layouts/container_layout.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/sass_assemble"/*.c "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/sass_machine"/*.c "${FILE_DEFS_FORMATS[@]}" \
    "$TESSERA"/tessera_client_{socket,jobs}.c "$TESSERA"/tessera_{paths,frame,self}.c "${PLATFORM_TESSERA_LINK[@]}" \
    "${PLATFORM_PROGRAMS[@]}" "$TOP/deps/base/includes/codecs/obsignatio/obsignatio_hash.cu" "$TOP/deps/tessera/includes/compute/tessera/obsignatio_seal.cu" ||
    { echo "  build failed: the carrier did not build"; exit 1; }
cc -std=c11 "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -O2 -Wall -Wextra \
    -I "$TOP/deps/orior/src/cu/engine" "${FILE_DEFS_MMGR_FLAGS[@]}" -o "$OUT/orior_measuring_stick_query" \
    "$NVIDIA/measuring_stick_query.c" "$NVIDIA"/measuring_stick_query/*.c "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/tables/nvidia_read.c" \
    "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/tables/choices.c" "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/tables/nvidia_print.c" "$INTERFACE/lstar_interface.c" "${PLATFORM_PROBE[@]}" \
    "$INTERFACE/interface_names.c" "${FILE_DEFS_FORMATS[@]}" "${FILE_DEFS_LINEA[@]}" "${EXACT_TYPES_PLATFORM[@]}" \
    "${EXACT_TYPES_CARCER[@]}" "${EXACT_TYPES_LIBRARIES[@]}" ||
    { echo "  build failed: the cross did not build"; exit 1; }
if [ -n "$RUN_ENDPOINT" ]; then
    source "$TOP/utils/maint/engine/tessera_build.sh"
    INCLUDES+=("${ENDPOINT_WORDS[@]}")
    exact_types_device_line || exit 1
    tessera_build "${EXACT_TYPES_DEVICE_LINE[@]}" || exit 1
fi
CARRIER="$OUT/orior_cubin_run"
CROSS="$OUT/orior_measuring_stick_query"
[ -f "$CARRIER.exe" ] && CARRIER="$CARRIER.exe"
[ -f "$CROSS.exe" ] && CROSS="$CROSS.exe"
TABLE="$TOP/deps/base/includes/file_defs/table"
FIRST="${ARCHES%% *}"
# the words of the carrier, of its pop and of its cross, as includes/compute/learn/pairs.c puts them (query_pairs_words_add)
#
# The queries read a machine file of the run: that of the tree with the places of the accepted kernel. The probe writes
# it, and the answers of the part (.ksc) go beside it
MACHINE="$TABLE/$FIRST.khw"
if [ -z "${SASS_PATTERN:-}" ] && [ -z "${SASS_LEARN:-}" ]; then
    mkdir -p "$OUT/sass/gate"
    cp "$TABLE/$FIRST.ksc" "$TABLE/$FIRST.ksc.ksg" "$OUT/sass/gate/" || exit 1
    MACHINE="$OUT/sass/gate/$FIRST.khw"
fi
CARRIED=(--carrier "$CARRIER" --faulted "$TABLE/$FIRST.faulted.txt" --gated gated.txt "$MACHINE"
    "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/elf64_nvidia.tsv"
    --pop "$CARRIER" --dry --diff-output-against-vendor --faulted "$TABLE/$FIRST.faulted.txt" "$MACHINE"
    "$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/elf64_nvidia.tsv"
    --cross "$CROSS" "$(type -P nvdisasm)" "SM${FIRST#sm_}" airlock.md gated.txt)
source "$TOP/src/cu/transpiler/lstar/protocol/qry_run.sh"
qry_writer_built "$OUT"
# With harness.py run interface_sass --build-only, the script stops here, before it starts a program
if [ -n "${HARNESS_BUILD_ONLY:-}" ]; then
    echo "  not run: the programs are built, and the run asked for the build alone"
    exit 0
fi
run_started "$OUT/qry"

# The daemon of the run starts here, and ends with the run. Its idle time is one hour, which is longer than the run
DAEMON_PID=""
daemon_stopped()
{
    [ -n "$DAEMON_PID" ] || return 0
    kill "$DAEMON_PID" 2> /dev/null
    wait "$DAEMON_PID" 2> /dev/null
    DAEMON_PID=""
    return 0
}
# run_started sets an exit step of its own, and a shell has one exit step. Thus this step does both. It ends the
# daemon, then the run where this script started it, with the exit code of the script
daemon_and_run_stopped()
{
    local code=$?
    daemon_stopped
    [ -n "${QRY_WRITER_PROCESS:-}" ] || return 0
    (exit "$code")
    run_stopped
}
if [ -n "$RUN_ENDPOINT" ]; then
    # a job that loses its daemon saves its work in the folder of the run
    export XDG_STATE_HOME="$OUT/state"
    mkdir -p -m 700 "$XDG_STATE_HOME" "$OUT/runtime" "$OUT/runtime/tessera" "$OUT/daemon_state" || exit 1
    "$OUT/tessera_daemon" --idle 3600000000 --state "$OUT/daemon_state" > "$OUT/tessera_daemon.log" 2>&1 &
    DAEMON_PID=$!
    trap daemon_and_run_stopped EXIT
    for _ in {1..100}; do
        [ -S "$RUN_ENDPOINT" ] && break
        sleep 0.1
    done
    [ -S "$RUN_ENDPOINT" ] || { echo "  the daemon of the run made no endpoint at $RUN_ENDPOINT"; cat "$OUT/tessera_daemon.log"; exit 1; }
    echo "  the daemon of the run answers at $RUN_ENDPOINT"
fi

# SASS_PATTERN names the sass folder of an earlier run. The probe asks the part how it loops against those cubins and
# the machine file that the tree holds for the first architecture. The probe learns nothing again
if [ -n "${SASS_PATTERN:-}" ]; then
    [ -f "$SASS_PATTERN/form_0.cubin" ] || { echo "  no form_0.cubin in $SASS_PATTERN"; exit 1; }
    "$BINARY" "$PROBE" "$SASS_PATTERN" loop "$TOP/deps/base/includes/file_defs/table/$FIRST.khw" "${CARRIED[@]}"
    STATUS=$?
    echo "  interface sass loop exit $STATUS"
    exit "$STATUS"
fi
mkdir -p "$OUT/sass"
# With SASS_LEARN set, the probe learns the machine again through the disassembler, bit by bit, past half an hour.
# With it unset, the probe puts the queries against the machine file that the tree holds for the first architecture
if [ -z "${SASS_LEARN:-}" ]; then
    "$BINARY" "$PROBE" "$OUT/sass" queries "$TABLE/$FIRST.khw" \
        "$NVIDIA/elf64_nvidia.tsv" "${CARRIED[@]}"
    STATUS=$?
    echo "  interface sass queries exit $STATUS"
    exit "$STATUS"
fi
"$BINARY" "$PROBE" "$OUT/sass" "$TOP/deps/base/includes/file_defs/table" "${CARRIED[@]}"
STATUS=$?
echo "  interface sass test exit $STATUS"
exit "$STATUS"
