#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# build_bar0.sh: builds the read-only BAR0 module of Linux (bar0_driver_linux.c) and its check (mmio_read_check.c)
# under build/harness/mmio. The script makes build products only, and it loads or signs nothing.
#
#     build_bar0.sh [<build folder of the kernel>]
#
# With no argument, the module is for the kernel that runs. The build needs the headers of that kernel, make and a C
# compiler. Exit 0 where the module and the check built, and 1 where one did not.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../../../.." && pwd)"
KERNEL="${1:-/lib/modules/$(uname -r)/build}"
OUT="$TOP/build/harness/mmio/linux"
if [ ! -f "$KERNEL/Makefile" ]; then
    echo "no headers of the kernel at $KERNEL; install them: apt-get install linux-headers-$(uname -r)"
    exit 1
fi
KERNEL="$(cd "$KERNEL" && pwd)"
mkdir -p "$OUT"
# The build of the kernel writes its products beside the source. Thus it gets a copy of the source in the build folder
cp "$HERE/bar0_driver_linux.c" "$OUT/bar0_driver_linux.c"
{
    echo "obj-m := bar0_driver_linux.o"
    # a write through the pointer to const stops the build
    echo "ccflags-y := -I$TOP/includes -Werror=discarded-qualifiers -Werror=incompatible-pointer-types"
} > "$OUT/Kbuild"
make -C "$KERNEL" M="$OUT" modules
echo "built: $OUT/bar0_driver_linux.ko"
echo "next: sudo $HERE/install_bar0.sh"
