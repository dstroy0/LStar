#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# Builds the programs of the stick (`measuring_stick.py`) and runs them on all of it, as `imp protocol stick engine` does. The
# part runs nothing. The script needs nvcc, cuobjdump and nvdisasm of the CUDA toolkit.
#
#   1. measuring_stick.py writes the kernels, nvcc compiles them, and cuobjdump gives the listing of nvcc.
#   2. The engine writes each kernel through cu.krs and sass.krs, and the run puts the files in the build folder.
#   3. The listing program reads the encodings of the engine back through nvdisasm.
#   4. The reader compares each kernel with that of nvcc, and writes its record.
#
# The engine writes the folds that it finds in sass.ksc, beside the rulesets that it reads. Thus the script gives it a
# copy of the tables in the build folder.
#
#     utils/test/src/cu/transpiler/vendor_bin_layouts/nvidia/measuring_stick_check.sh
set -u

TOP="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../../../../.." && pwd)"
source "$TOP/utils/tools/toolchain_where.sh"
source "$TOP/includes/build_sources.sh"
LAYOUTS="$TOP/src/cu/transpiler/vendor_bin_layouts"
NVIDIA="$LAYOUTS/nvidia"
SCAFFOLDING="$NVIDIA/scaffolding"
INTERFACE="$TOP/src/cu/transpiler/lstar/interface"
BASE="$TOP/deps/base/includes"
EXPORT="$TOP/deps/export/includes"
ORIOR="$TOP/deps/orior/src/cu"
OUT="${BUILD_OUT:-$TOP/build/measuring_stick_check}"
mkdir -p "$OUT/objects"

for tool in nvcc cuobjdump nvdisasm; do
    type -P "$tool" > /dev/null || export PATH="$PATH:$(toolchain_folder cuda "$tool" 2> /dev/null)"
    type -P "$tool" > /dev/null || { echo "  not run: no $tool is on the PATH"; exit 0; }
done
PYTHON="$(command -v python3 || command -v python)"

# the copy of the tables, and of the source that finds their folder from its own path
TREE="$OUT/tree/includes/file_defs"
rm -rf "$OUT/tree"
mkdir -p "$TREE/table" "$TREE/krs/ruleset_flat"
cp "$BASE"/file_defs/table/*.{krs,klm,krf,kdm,khw,ksc,gsm,ksg} "$TREE/table/" || exit 1
cp "$BASE/file_defs/krs/ruleset_flat/files.cu" "$TREE/krs/ruleset_flat/" || exit 1

INCLUDES=(-I "$ORIOR/engine" -I "$BASE/codecs/crc" -I "$ORIOR/engine/analysis/cycle" -I "$ORIOR/transpiler/rmc"
    -I "$EXPORT/text/parsers" -I "$BASE/text/parsers" -I "$ORIOR/engine/analysis/keymath"
    -I "$ORIOR/engine/analysis/key_schedule" -I "$EXPORT/base/exact_types/integers"
    -I "$BASE/base/exact_types/integers" -I "$SCAFFOLDING" -I "$TOP/deps/orior/utils/test/src/cu/engine/analysis/cycle"
    -I "$INTERFACE" -I "$BASE/file_defs/krs/ruleset_flat" "${FILE_DEFS_MMGR_FLAGS[@]}")

# c_objects NAME SOURCE...: the C sources compiled, their objects into the array NAME
c_objects()
{
    local -n c_objects_set="$1"
    shift
    local source object
    for source in "$@"; do
        object="$OUT/objects/$(printf '%s' "${source#"$TOP"/}" | tr '/' '_').o"
        cc -std=c11 "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -O2 -w \
            "${INCLUDES[@]}" -c "$source" -o "$object" || exit 1
        c_objects_set+=("$object")
    done
}

# cu_objects NAME SOURCE...: the C++ sources compiled for the host, their objects into the array NAME
cu_objects()
{
    local -n cu_objects_set="$1"
    shift
    local source object
    for source in "$@"; do
        case "$(basename "$source")" in
            asm_printer_*.cu | codegen*.cu) continue ;;
            *) ;;
        esac
        object="$OUT/objects/$(printf '%s' "${source#"$TOP"/}" | tr '/' '_').o"
        "$FILE_DEFS_CXX" "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -std=c++20 -O2 -w \
            "${INCLUDES[@]}" -DPLATFORM_DEVICE_ABSENT -x c++ -c "$source" -o "$object" || exit 1
        cu_objects_set+=("$object")
    done
}

# program_linked NAME OBJECT...: the program NAME in the build folder
program_linked()
{
    local program="$OUT/$1"
    shift
    "$FILE_DEFS_CXX" "${FILE_DEFS_LTO_CC[@]}" "${PLATFORM_LINUX_WORDS[@]+"${PLATFORM_LINUX_WORDS[@]}"}" -o "$program" "$@" \
        "${EXACT_TYPES_LIBRARIES[@]}" || { echo "  build failed: $(basename "$program") did not link"; exit 1; }
}

COMMON=()
c_objects COMMON "${FILE_DEFS_FORMATS[@]}" "${FILE_DEFS_LINEA[@]}" "${EXACT_TYPES_PLATFORM[@]}" "${EXACT_TYPES_CARCER[@]}"
TOOLS=()
c_objects TOOLS "$INTERFACE"/{lstar_interface,interface_names}.c "${PLATFORM_PROBE[@]}"
ENGINE=()
c_objects ENGINE "$NVIDIA"/sass_machine/*.c "$NVIDIA"/sass_assemble/*.c "$SCAFFOLDING/interface_sass_probe_class.c" \
    "${EXACT_TYPES_INTEGERS[@]}" "$EXPORT"/text/regexp/regexp_{atoms,characters,match,names,read,walk}.c \
    "$TOP/src/cu/transpiler/lstar/protocol/table/table_regexp_cells.c"
FLAT=()
for source in "$BASE"/file_defs/krs/ruleset_flat/*.cu; do
    [ "$(basename "$source")" = files.cu ] || FLAT+=("$source")
done
cu_objects ENGINE "$ORIOR/engine/analysis/keymath/keymath.cu" "$ORIOR/engine/analysis/key_schedule/key_schedule.cu" \
    "$ORIOR"/transpiler/rmc/*.cu "${FLAT[@]}" "$TREE/krs/ruleset_flat/files.cu" "$SCAFFOLDING"/{cu_target,sass_target}.cu \
    "$NVIDIA/measuring_stick_engine.cpp"
program_linked measuring_stick_engine "${ENGINE[@]}" "${COMMON[@]}"
READER=()
c_objects READER "$NVIDIA/measuring_stick_read.c"
program_linked measuring_stick_read "${READER[@]}" "${COMMON[@]}"
LISTING=()
c_objects LISTING "$NVIDIA/cubin_listing.c" "$NVIDIA"/cubin_listing/*.c "$NVIDIA/cubin_write.c" \
    "$LAYOUTS"/container_{write,pattern,layout}.c
program_linked cubin_listing "${LISTING[@]}" "${TOOLS[@]}" "${COMMON[@]}"

source "$TOP/src/cu/transpiler/lstar/protocol/qry_run.sh"
qry_writer_built "$OUT"
cd "$TOP" || exit 1

STICK="$OUT/stick"
ENGINE_OUT="$STICK/engine"
rm -rf "$STICK"
mkdir -p "$ENGINE_OUT"
"$PYTHON" "$NVIDIA/measuring_stick.py" "$STICK/measuring_stick.cu" "$STICK/measuring_stick.tsv" || exit 1
nvcc "${PLATFORM_LINUX_NVCC_WORDS[@]+"${PLATFORM_LINUX_NVCC_WORDS[@]}"}" -cubin -arch=sm_86 -O3 -diag-suppress 177 \
    -o "$STICK/measuring_stick.cubin" "$STICK/measuring_stick.cu" || { echo "  nvcc did not compile the stick"; exit 1; }
cuobjdump -sass "$STICK/measuring_stick.cubin" > "$STICK/measuring_stick.sass" || exit 1

# The engine leaves its files with the writer of its run, which writes them as the run ends. The next run reads them
run_started "$STICK/qry"
"$OUT/measuring_stick_engine" "$STICK/measuring_stick.cu" "$STICK/measuring_stick.sass" "$ENGINE_OUT" ||
    { echo "  the engine did not write the stick"; exit 1; }
"$QRY_WRITER" --stop "$QRY"
wait "$QRY_WRITER_PROCESS" || { echo "  the writer of the engine's run did not end with 0"; exit 1; }
unset QRY
[ -s "$ENGINE_OUT/engine.tsv" ] || { echo "  the engine left no engine.tsv"; exit 1; }

run_started "$STICK/qry"
awk -F '\t' -v folder="$ENGINE_OUT" '$2 == "answered" { print folder "/" $1 ".bin" }' "$ENGINE_OUT/engine.tsv" > "$STICK/codes.txt"
run_filed "$STICK/codes.txt" < "$STICK/codes.txt" || exit 1
"$OUT/cubin_listing" "$STICK/measuring_stick.cubin" measuring_stick_ SM86 "$(type -P nvdisasm)" \
    "${STICK#"$TOP"/}/codes.txt" || { echo "  the vendor did not read the codes of the engine"; exit 1; }
"$OUT/measuring_stick_read" "$STICK/measuring_stick.sass" "$STICK/measuring_stick.tsv" "$TREE/table/sass.krs" \
    "$STICK/measuring_stick.md" "$ENGINE_OUT/engine.tsv" "$ENGINE_OUT"
STATUS=$?
echo "  measuring stick: $(($(wc -l < "$STICK/measuring_stick.tsv") - 1)) kernels, $(wc -l < "$STICK/codes.txt") answered, exit $STATUS"
exit "$STATUS"
