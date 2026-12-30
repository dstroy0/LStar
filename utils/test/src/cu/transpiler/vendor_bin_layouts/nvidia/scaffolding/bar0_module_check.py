# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
# The reads of the device of the BAR0 module, for bar0_module_check.sh. It takes the base and the size of the aperture.
import fcntl
import os
import struct
import sys

PATH = "/dev/gpu_bar0"
# MMIO_LINUX_EXTENT and MMIO_READ_WORDS_MAX of transpiler_mmio_calls.h
EXTENT = 0x8010B000
WORDS_MAX = 1024


def refused(call):
    """Whether the kernel refuses the call"""
    try:
        call()
    except OSError:
        return True
    return False


def main():
    base, size = (int(word, 16) for word in sys.argv[1:3])
    device = os.open(PATH, os.O_RDONLY)
    held = struct.unpack("QQ", fcntl.ioctl(device, EXTENT, bytes(16)))
    checks = {
        "the extent is the aperture": held == (base, size),
        "a read of one word gives four bytes": len(os.pread(device, 4, 0)) == 4,
        "a read moves nothing of the next": len(os.pread(device, 4, 0)) == 4,
        "an offset inside a word is refused": refused(lambda: os.pread(device, 4, 2)),
        "a count inside a word is refused": refused(lambda: os.pread(device, 3, 0)),
        "a read past the end is refused": refused(lambda: os.pread(device, 8, size - 4)),
        "a read from the end is refused": refused(lambda: os.pread(device, 4, size)),
        "a read past the max words is refused": refused(lambda: os.pread(device, (WORDS_MAX + 1) * 4, 0)),
        "another control code is refused": refused(lambda: fcntl.ioctl(device, EXTENT + 1, bytes(16))),
        "an open for a write is refused": refused(lambda: os.open(PATH, os.O_WRONLY)),
    }
    os.close(device)
    for name, passed in checks.items():
        print("  %s %s" % ("ok  " if passed else "FAIL", name))
    return 0 if all(checks.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
