// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// bar0_driver_linux.c: the kernel module of Linux that maps the BAR0 register aperture of the GPU. It is the
// counterpart of bar0_driver.c on Windows. It passes the 32-bit registers of the part to the userspace reader
// (transpiler_mmio_calls.h, linux_mmio_read.c).
//
// The module takes the physical base and size of the aperture from its parameters, bar0_base and bar0_size. The script
// install_bar0.sh reads them from the PCI bus and gives them. The device has no write call. The module holds the
// aperture through a pointer to const, and the build stops on a write through it. Thus the module listens to the part
// and never writes it.
//
// The module binds to no device. It maps a fixed physical range, and it does not contend with the driver of the vendor
// for the part. The aperture unmaps when the module unloads.
//
// A read of the device at byte offset n gives the registers from offset n of BAR0. The offset and the count are whole
// 32-bit words, and the read stays inside the aperture. One control code gives the extent of the aperture.
//
// The build of the kernel alone compiles this file, and it compiles to nothing in any other build.
#if defined(__linux__) && defined(__KERNEL__)
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/uaccess.h>

#include "compute/transpiler/transpiler_mmio/transpiler_mmio_calls.h"

// the max size of the aperture, as bar0_driver.c bounds it, so that a wrong parameter maps nothing absurd
#define BAR0_SIZE_MAX 0x10000000ULL

static unsigned long long bar0_base;
module_param(bar0_base, ullong, 0444);
MODULE_PARM_DESC(bar0_base, "the physical base of BAR0");

static unsigned long long bar0_size;
module_param(bar0_size, ullong, 0444);
MODULE_PARM_DESC(bar0_size, "the size of BAR0 in bytes");

// the aperture mapped at load, NULL before the map
static const void __iomem *s_bar0;

// The registers from the offset of the read, one 32-bit word at a time. The answer is the count of bytes, or the error
// where the read is not whole words inside the aperture
static ssize_t bar0_read(struct file *file, char __user *out, size_t count, loff_t *at)
{
    u32 __user *const words = (u32 __user *)out;
    const size_t wanted = count / sizeof(u32);
    size_t word;

    if ((wanted == 0u) || (wanted > MMIO_READ_WORDS_MAX) || ((count % sizeof(u32)) != 0u))
    {
        return -EINVAL;
    }
    if ((*at < 0) || (((unsigned long long)*at % sizeof(u32)) != 0u) || ((unsigned long long)*at > bar0_size) ||
        (count > (bar0_size - (unsigned long long)*at)))
    {
        return -EINVAL;
    }
    for (word = 0u; word < wanted; word += 1u)
    {
        if (put_user(readl(s_bar0 + *at + (word * sizeof(u32))), words + word))
        {
            return -EFAULT;
        }
    }
    *at += (loff_t)count;
    return (ssize_t)count;
}

// the extent of the mapped aperture, for the one control code that the device answers
static long bar0_control(struct file *file, unsigned int code, unsigned long out)
{
    const MmioExtent extent = {bar0_base, bar0_size};

    if (code != MMIO_LINUX_EXTENT)
    {
        return -ENOTTY;
    }
    return copy_to_user((void __user *)out, &extent, sizeof(extent)) ? -EFAULT : 0;
}

static const struct file_operations s_operations = {
    .owner = THIS_MODULE,
    .read = bar0_read,
    .unlocked_ioctl = bar0_control,
    .llseek = default_llseek,
};

// each user can read the device, as on Windows, and no user can write it
static struct miscdevice s_device = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = MMIO_LINUX_NAME,
    .fops = &s_operations,
    .mode = 0444,
};

// The module loaded: the aperture mapped and the device made. Where a step fails, the call leaves nothing mapped
static int __init bar0_loaded(void)
{
    int status;

    if ((bar0_base == 0ULL) || (bar0_size == 0ULL) || (bar0_size > BAR0_SIZE_MAX) ||
        ((bar0_size % sizeof(u32)) != 0ULL))
    {
        return -EINVAL;
    }
    s_bar0 = ioremap(bar0_base, bar0_size);
    if (s_bar0 == NULL)
    {
        return -ENOMEM;
    }
    status = misc_register(&s_device);
    if (status != 0)
    {
        // iounmap takes a pointer to volatile const on some processors and not on others
        iounmap((void __iomem *)s_bar0);
    }
    return status;
}

// the module unloaded: the device removed first, so that no read finds the aperture unmapped
static void __exit bar0_unloaded(void)
{
    misc_deregister(&s_device);
    iounmap((void __iomem *)s_bar0);
}

module_init(bar0_loaded);
module_exit(bar0_unloaded);

MODULE_DESCRIPTION("The BAR0 register aperture of the GPU, read only");
MODULE_AUTHOR("Douglas Quigg (dstroy0)");
// The kernel accepts a fixed list of license names, and the AGPL is not in it. This name gives the module the symbols
// that the kernel exports to each module, and no others
MODULE_LICENSE("Proprietary");
#endif
