#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# bar0_module_check.sh: the BAR0 module of Linux, built, loaded and read on a machine with no GPU. The aperture is the
# I/O APIC, 4096 bytes at 0xfec00000 on each PC. A read of its first register changes nothing. The check asks for the
# extent, a read, and each read and each load that the module must refuse. Then DKMS builds and loads it, and the check
# reads it again. It needs root through sudo with no password, and the headers of the kernel that runs.
# bar0_module_check.py reads the device.
#
#     utils/test/src/cu/transpiler/vendor_bin_layouts/nvidia/scaffolding/bar0_module_check.sh
#
# Exit 0 where each check passes, and 1 where one fails.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../../../../../.." && pwd)"
SCRIPTS="$TOP/src/cu/transpiler/vendor_bin_layouts/nvidia/scaffolding"
MODULE="$TOP/build/harness/mmio/linux/bar0_driver_linux.ko"
FAILED=0

checked() {
    if [ "$2" -eq "$3" ]; then
        echo "  ok   $1"
    else
        echo "  FAIL $1: exit $2, expected $3"
        FAILED=1
    fi
}

bash "$SCRIPTS/build_bar0.sh" || exit 1
sudo insmod "$MODULE" 2> /dev/null
checked "a load with no aperture fails" "$?" 1
sudo insmod "$MODULE" bar0_base=0xfec00000 bar0_size=0x20000000 2> /dev/null
checked "a load past the max size fails" "$?" 1
sudo bash "$SCRIPTS/install_bar0.sh" --base fec00000 --size 1000
checked "the install loads the module" "$?" 0
python3 -I "$HERE/bar0_module_check.py" 0xfec00000 0x1000
checked "the reads of a user with no root" "$?" 0
sudo bash "$SCRIPTS/install_bar0.sh" --remove
checked "the install unloads the module" "$?" 0
[ ! -e /dev/gpu_bar0 ]
checked "the device goes with the module" "$?" 0
if command -v dkms > /dev/null; then
    sudo bash "$SCRIPTS/install_bar0.sh" --dkms --base fec00000 --size 1000
    checked "DKMS builds the module, and the install loads it" "$?" 0
    python3 -I "$HERE/bar0_module_check.py" 0xfec00000 0x1000
    checked "the reads of the module of DKMS" "$?" 0
    sudo bash "$SCRIPTS/install_bar0.sh" --dkms --base fec00000 --size 1000
    checked "a second install loads the module that DKMS keeps" "$?" 0
    sudo bash "$SCRIPTS/install_bar0.sh" --remove
    checked "the install takes the module out of DKMS" "$?" 0
    [ -z "$(dkms status bar0_driver_linux)" ]
    checked "DKMS has the module no more" "$?" 0
else
    echo "  no dkms on this machine, and its part of the check does not run"
fi
sudo dmesg | grep -iE "bar0_driver|gpu_bar0|call trace" | tail -20
echo "test exit $FAILED"
exit "$FAILED"
