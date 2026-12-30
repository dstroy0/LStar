// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// test_text_order.c: the cases of one source, named below.
// Each function of the source gets a case that shows what it does. The source:
// includes/text/text_order.h
#include "utils/test/support/suite.h"
#include "text/text_order.h"

void setUp(void)
{
    cli_unity_begun();
}

void tearDown(void)
{
}

void test_the_order_is_that_of_the_first_byte_apart(void)
{
    TEST_ASSERT_LESS_THAN_INT(0, text_capped_order("IADD", "IMAD", 16u));
    TEST_ASSERT_GREATER_THAN_INT(0, text_capped_order("IMAD", "IADD", 16u));
    TEST_ASSERT_EQUAL_INT(0, text_capped_order("IADD", "IADD", 16u));
    // a byte past 127 comes after each letter
    TEST_ASSERT_GREATER_THAN_INT(0, text_capped_order("\xc3", "z", 16u));
}

void test_a_text_that_begins_another_comes_first(void)
{
    TEST_ASSERT_LESS_THAN_INT(0, text_capped_order("IADD", "IADD3", 16u));
    TEST_ASSERT_GREATER_THAN_INT(0, text_capped_order("IADD3", "IADD", 16u));
    TEST_ASSERT_LESS_THAN_INT(0, text_capped_order("", "I", 16u));
}

void test_the_order_reads_no_byte_past_the_cap(void)
{
    TEST_ASSERT_EQUAL_INT(0, text_capped_order("ladder.add", "ladder.same", 7u));
    TEST_ASSERT_LESS_THAN_INT(0, text_capped_order("ladder.add", "ladder.same", 8u));
}

void test_the_end_leaves_out_the_bytes_of_the_set_at_the_end(void)
{
    TEST_ASSERT_EQUAL_UINT64(6u, text_end_outside("MOV R1;  ;", 10u, " ;"));
    TEST_ASSERT_EQUAL_UINT64(6u, text_end_outside("MOV R1", 6u, " ;"));
    TEST_ASSERT_EQUAL_UINT64(5u, text_end_outside("  MOV", 5u, " ;"));
    TEST_ASSERT_EQUAL_UINT64(0u, text_end_outside(" ; ", 3u, " ;"));
    TEST_ASSERT_EQUAL_UINT64(0u, text_end_outside("", 0u, " ;"));
}

void test_a_terminator_inside_the_length_ends_the_walk(void)
{
    // neither run moves at the terminator, and the walk ends there
    TEST_ASSERT_EQUAL_UINT64(3u, text_end_outside("MOV\0R1", 6u, " ;"));
}

void test_the_folder_of_a_path_ends_at_its_last_slash_of_either_kind(void)
{
    char folder[32];
    text_folder_of("a/b/c.krs", folder, EMBED_SIZEOF(folder));
    TEST_ASSERT_EQUAL_STRING("a/b", folder);
    text_folder_of("a\\b\\c.krs", folder, EMBED_SIZEOF(folder));
    TEST_ASSERT_EQUAL_STRING("a\\b", folder);
    text_folder_of("a/b\\c.krs", folder, EMBED_SIZEOF(folder));
    TEST_ASSERT_EQUAL_STRING("a/b", folder);
    text_folder_of("a\\b/c.krs", folder, EMBED_SIZEOF(folder));
    TEST_ASSERT_EQUAL_STRING("a\\b", folder);
    text_folder_of("c.krs", folder, EMBED_SIZEOF(folder));
    TEST_ASSERT_EQUAL_STRING(".", folder);
}

void test_a_file_beside_a_source_is_in_its_folder(void)
{
    char path[32];
    text_beside_source("src/cu/write.c", "forms.tsv", path, EMBED_SIZEOF(path));
    TEST_ASSERT_EQUAL_STRING("src/cu/forms.tsv", path);
    text_beside_source("write.c", "forms.tsv", path, EMBED_SIZEOF(path));
    TEST_ASSERT_EQUAL_STRING("forms.tsv", path);
}
