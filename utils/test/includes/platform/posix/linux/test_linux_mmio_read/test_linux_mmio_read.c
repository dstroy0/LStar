// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// test_linux_mmio_read.c: the cases of one source, named below.
// Each function of the source gets a case that shows what it does. The source:
// includes/platform/posix/linux/linux_mmio_read.c
//
// Stand-ins take the calls of the kernel, so that no case needs the module or the part. bar0_module_check.sh loads the
// module itself
#include "utils/test/support/suite.h"

void setUp(void)
{
    cli_unity_begun();
}

void tearDown(void)
{
}

#if defined(__linux__)
#include "platform/posix/posix_kernel.h"

// what the kernel answers to each call, and what the last call of each requested
static int s_opened;
static int s_open_flags;
static int s_closed;
static int s_control_answer;
static unsigned long s_control_code;
static kernel_ssize s_read_answer;
static kernel_offset s_read_at;
static unsigned long long s_read_bytes;

static int open_given(const char *path, int flags, kernel_mode mode)
{
    (void)mode;
    TEST_ASSERT_EQUAL_STRING("/dev/gpu_bar0", path);
    s_open_flags = flags;
    return s_opened;
}

static int close_given(int descriptor)
{
    s_closed = descriptor;
    return 0;
}

static int control_given(int descriptor, unsigned long request, void *argument)
{
    // the extent as the module gives it: the base, then the size
    unsigned long long *const extent = argument;
    TEST_ASSERT_EQUAL_INT(7, descriptor);
    s_control_code = request;
    extent[0] = 0xfa000000ULL;
    extent[1] = 0x1000000ULL;
    return s_control_answer;
}

static kernel_ssize pread_given(int descriptor, void *bytes, embed_word count, kernel_offset at)
{
    TEST_ASSERT_EQUAL_INT(7, descriptor);
    ((unsigned int *)bytes)[0] = 0xb74000a1u;
    s_read_at = at;
    s_read_bytes = count;
    return s_read_answer;
}

#define kernel_open open_given
#define kernel_close close_given
#define kernel_ioctl control_given
#define kernel_pread pread_given
#include "platform/posix/linux/linux_mmio_read.c"
#undef kernel_open
#undef kernel_close
#undef kernel_ioctl
#undef kernel_pread

void test_the_device_opens_read_only_and_none_where_the_module_is_not_loaded(void)
{
    s_opened = 7;
    TEST_ASSERT_EQUAL_UINT64(7u, mmio_open());
    TEST_ASSERT_EQUAL_INT(KERNEL_O_RDONLY, s_open_flags & KERNEL_O_ACCMODE);
    s_opened = -1;
    TEST_ASSERT_EQUAL_UINT64(MMIO_DEVICE_NONE, mmio_open());
}

void test_a_close_closes_the_device_and_nothing_where_none_opened(void)
{
    s_closed = -1;
    mmio_close(MMIO_DEVICE_NONE);
    TEST_ASSERT_EQUAL_INT(-1, s_closed);
    mmio_close(7u);
    TEST_ASSERT_EQUAL_INT(7, s_closed);
}

void test_the_extent_is_the_base_and_the_size_of_the_module(void)
{
    unsigned long long base = 0u;
    unsigned long long size = 0u;
    s_control_answer = -1;
    TEST_ASSERT_FALSE(mmio_extent(7u, &base, &size));
    TEST_ASSERT_EQUAL_UINT64(0u, base);
    s_control_answer = 0;
    TEST_ASSERT_TRUE(mmio_extent(7u, &base, &size));
    TEST_ASSERT_EQUAL_UINT64(0x8010b000u, s_control_code);
    TEST_ASSERT_EQUAL_UINT64(0xfa000000u, base);
    TEST_ASSERT_EQUAL_UINT64(0x1000000u, size);
}

void test_a_read_gives_every_word_or_fails(void)
{
    static unsigned int s_words[MMIO_READ_WORDS_MAX];
    TEST_ASSERT_FALSE(mmio_read(7u, 0u, 0u, s_words));
    TEST_ASSERT_FALSE(mmio_read(7u, 0u, MMIO_READ_WORDS_MAX + 1u, s_words));
    s_read_answer = 8;
    TEST_ASSERT_TRUE(mmio_read(7u, 0x9400u, 2u, s_words));
    TEST_ASSERT_EQUAL_UINT64(0x9400u, s_read_at);
    TEST_ASSERT_EQUAL_UINT64(8u, s_read_bytes);
    TEST_ASSERT_EQUAL_HEX32(0xb74000a1u, s_words[0]);
    s_read_answer = 4;
    TEST_ASSERT_FALSE(mmio_read(7u, 0x9400u, 2u, s_words));
    s_read_answer = -1;
    TEST_ASSERT_FALSE(mmio_read(7u, 0x9400u, 2u, s_words));
}
#else
void test_the_device_opens_read_only_and_none_where_the_module_is_not_loaded(void)
{
    TEST_IGNORE_MESSAGE("the module is for Linux");
}

void test_a_close_closes_the_device_and_nothing_where_none_opened(void)
{
    TEST_IGNORE_MESSAGE("the module is for Linux");
}

void test_the_extent_is_the_base_and_the_size_of_the_module(void)
{
    TEST_IGNORE_MESSAGE("the module is for Linux");
}

void test_a_read_gives_every_word_or_fails(void)
{
    TEST_IGNORE_MESSAGE("the module is for Linux");
}
#endif
