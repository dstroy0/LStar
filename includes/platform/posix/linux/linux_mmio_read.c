// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// linux_mmio_read.c: the userspace reader of the GPU's BAR0 register aperture on Linux, through the kernel module
// bar0_driver_linux.c (transpiler_mmio_calls.h). It opens the device of the module read-only, queries the extent that
// the module mapped, and reads 32-bit registers at their offset. No call writes the part, and the device has no write
#include "compute/transpiler/transpiler_mmio/transpiler_mmio_calls.h"
#include "embed_types.h"

#if (defined(__linux__))
#include "platform/posix/posix_kernel.h"

unsigned long long mmio_open(void)
{
    const int device = kernel_open(MMIO_LINUX_PATH, KERNEL_O_RDONLY | KERNEL_O_CLOEXEC, 0u);
    // Explicit cast keeps the descriptor, which is not negative here, as the word that the caller holds
    return (device < 0) ? MMIO_DEVICE_NONE : (unsigned long long)device;
}

void mmio_close(unsigned long long device)
{
    if (device != MMIO_DEVICE_NONE)
    {
        // Explicit cast takes the word back as the descriptor that it widened from
        (void)kernel_close((int)device);
    }
}

int mmio_extent(unsigned long long device, unsigned long long *base, unsigned long long *size)
{
    MmioExtent extent;
    // Explicit cast takes the word back as the descriptor that it widened from
    if (kernel_ioctl((int)device, MMIO_LINUX_EXTENT, &extent) != 0)
    {
        return 0;
    }
    *base = extent.base;
    *size = extent.size;
    return 1;
}

int mmio_read(unsigned long long device, unsigned int offset, unsigned int words, unsigned int *out)
{
    if ((words == 0u) || (words > MMIO_READ_WORDS_MAX))
    {
        return 0;
    }
    const embed_word wanted = (embed_word)words * EMBED_SIZEOF(unsigned int);
    // Explicit casts: the descriptor from its word, and the count as the signed answer of the call
    return kernel_pread((int)device, out, wanted, (kernel_offset)offset) == (kernel_ssize)wanted;
}
#endif
