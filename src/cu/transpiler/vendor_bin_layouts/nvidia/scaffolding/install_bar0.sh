#!/usr/bin/env bash
# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# install_bar0.sh: loads the read-only BAR0 module of Linux, and points it at the register aperture of the card. Run it
# as root. The script finds BAR0 on the PCI bus, unless the caller gives a base and a size. Nothing here or in the
# module writes the part.
#
#     install_bar0.sh [--module <path to the .ko>] [--base <hex>] [--size <hex>] [--sign] [--remove]
#
# A machine with Secure Boot loads only a module that an enrolled key signed. The option --sign makes a key once, signs
# the module with it, and requests its enrollment. The firmware asks for that enrollment at the next boot. The option
# --remove unloads the module.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../../../.." && pwd)"
NAME=bar0_driver_linux
MODULE="$TOP/build/harness/mmio/linux/$NAME.ko"
KEYS=/var/lib/bar0_driver
BASE=""
SIZE=""
SIGN=0
REMOVE=0
while [ "$#" -gt 0 ]; do
    case "$1" in
        --module) MODULE="$2"; shift 2 ;;
        --base) BASE="0x${2#0x}"; shift 2 ;;
        --size) SIZE="0x${2#0x}"; shift 2 ;;
        --sign) SIGN=1; shift ;;
        --remove) REMOVE=1; shift ;;
        *) echo "install_bar0.sh does not take $1"; exit 1 ;;
    esac
done
if [ "$(id -u)" -ne 0 ]; then
    echo "run this as root: it loads a kernel module"
    exit 1
fi
if [ "$REMOVE" -eq 1 ]; then
    [ ! -d "/sys/module/$NAME" ] || rmmod "$NAME"
    echo "module $NAME unloaded"
    exit 0
fi
if [ ! -f "$MODULE" ]; then
    echo "no module at $MODULE; build it first with build_bar0.sh"
    exit 1
fi

# BAR0: the 16 MiB (0x1000000) register aperture of the NVIDIA card. The script finds the display adapter by its vendor
# (10de) and its class (03). The first line of its resource file gives the first and the last address of BAR0
if [ -z "$BASE" ] || [ -z "$SIZE" ]; then
    BASE=""
    for card in /sys/bus/pci/devices/*; do
        [ -f "$card/vendor" ] && [ "$(cat "$card/vendor")" = 0x10de ] || continue
        case "$(cat "$card/class")" in 0x03*) ;; *) continue ;; esac
        read -r first last _ < "$card/resource"
        if [ "$((last - first + 1))" -eq "$((0x1000000))" ]; then
            BASE="$first"
            SIZE=0x1000000
            break
        fi
    done
    if [ -z "$BASE" ]; then
        echo "no NVIDIA card with a 16 MiB BAR0 found; pass --base and --size in hex"
        exit 1
    fi
fi
echo "BAR0 base $BASE, size $SIZE"

if [ "$SIGN" -eq 1 ]; then
    if [ ! -f "$KEYS/key.pem" ]; then
        mkdir -p "$KEYS"
        chmod 700 "$KEYS"
        openssl req -new -x509 -newkey rsa:2048 -nodes -days 36500 -subj "/CN=Bar0TestCert/" -outform DER \
            -keyout "$KEYS/key.pem" -out "$KEYS/key.der"
    fi
    "/lib/modules/$(uname -r)/build/scripts/sign-file" sha256 "$KEYS/key.pem" "$KEYS/key.der" "$MODULE"
    echo "signed: $MODULE"
    if command -v mokutil > /dev/null && mokutil --sb-state 2> /dev/null | grep -q enabled &&
        ! mokutil --test-key "$KEYS/key.der" 2> /dev/null | grep -q "already enrolled"; then
        mokutil --import "$KEYS/key.der"
        echo "reboot, enroll the key in the firmware's screen, then run install_bar0.sh again"
        exit 1
    fi
fi

[ ! -d "/sys/module/$NAME" ] || rmmod "$NAME"
if ! insmod "$MODULE" "bar0_base=$BASE" "bar0_size=$SIZE"; then
    echo "insmod failed. If the key was rejected, Secure Boot is on: run install_bar0.sh --sign"
    exit 1
fi
echo "module $NAME loaded; read it with mmio_read_check"
