// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// opening.c: the place the least opening begins at and the probe place, each read from the part's .ksc
#include "opening.h"
#include "platform/platform.h"
#include "cellularum_laboro/cellularum_laboro.h"

#include "file_defs/ksc/ksc.h"
#include "text/text_order.h"

// the word of the row `run answers <k> <question>` of the .ksc at `ksc_path` whose question begins with `question`, or
// `none` where no such row is or the file is not there
static unsigned int opening_row_read(const char *ksc_path, const char *question, unsigned int none)
{
    static KscFile s_file;
    static KscRow s_row;
    unsigned int word = none;
    ksc_read(&s_file, ksc_path);
    KfileLinesWalk walk = {0};
    for (unsigned int at = 0u; at < s_file.lines; at += 1u)
    {
        const char *const line = kfile_lines_line(&s_file, &walk, at);
        if ((line != EMBED_NULL) && ksc_row_read(line, "run", &s_row) &&
            (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_row.answer, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                        .other = "answers", .ci = EMBED_FALSE)) &&
            (text_capped_order(s_row.question, question,
                               (embed_word)(EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = question,
                                                       .cap = PLATFORM_TEXT_TO_TERMINATOR))) == 0))
        {
            word = (unsigned int)s_row.value;
        }
    }
    kfile_lines_walk_end(&walk);
    ksc_free(&s_file);
    return word;
}

unsigned int khw_opening_read(const char *ksc_path)
{
    return opening_row_read(ksc_path, "opening least", 0u);
}

unsigned int khw_probe_place_read(const char *ksc_path)
{
    return opening_row_read(ksc_path, "probe place", KHW_PROBE_PLACE_NONE);
}

int khw_field_covering_read(const char *ksc_path, unsigned int first, unsigned int last, unsigned int *field_first,
                            unsigned int *field_bits)
{
    static KscFile s_file;
    int found = 0;
    unsigned int narrowest = 0u;
    ksc_read(&s_file, ksc_path);
    KfileLinesWalk walk = {0};
    for (unsigned int at = 0u; at < s_file.lines; at += 1u)
    {
        char name[64];
        unsigned int from = 0u;
        unsigned int width = 0u;
        const char *const line = kfile_lines_line(&s_file, &walk, at);
        if ((line != EMBED_NULL) && ksc_field_read(line, name, EMBED_SIZEOF(name), &from, &width) && (width != 0u) &&
            (from <= first) && (last < (from + width)) && (!found || (width < narrowest)))
        {
            *field_first = from;
            *field_bits = width;
            narrowest = width;
            found = 1;
        }
    }
    kfile_lines_walk_end(&walk);
    ksc_free(&s_file);
    return found;
}

int khw_guard_field_read(const char *ksc_path, unsigned int *first, unsigned int *bits)
{
    static KscFile s_file;
    int found = 0;
    ksc_read(&s_file, ksc_path);
    KfileLinesWalk walk = {0};
    for (unsigned int at = 0u; at < s_file.lines; at += 1u)
    {
        char name[64];
        unsigned int from = 0u;
        unsigned int width = 0u;
        const char *const line = kfile_lines_line(&s_file, &walk, at);
        if ((line != EMBED_NULL) && ksc_field_read(line, name, EMBED_SIZEOF(name), &from, &width) &&
            (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = "guard",
                        .ci = EMBED_FALSE)))
        {
            *first = from;
            *bits = width;
            found = 1;
        }
    }
    kfile_lines_walk_end(&walk);
    ksc_free(&s_file);
    return found;
}
