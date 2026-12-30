// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// text_order.h: what the sources of LStar read of a plain text. That is the order of two texts, the end of a text less
// the bytes of a set, and the folder of a path
#ifndef TEXT_ORDER_H
#define TEXT_ORDER_H

#include "cellularum_laboro/cellularum_laboro.h"
#include "embed_types.h"
#include "platform/platform.h"
#include "verba_scribo/verba_scribo.h"

// The order of the texts `left` and `right`, each read to its terminator or to `cap`. Below 0 where `left` comes
// first, 0 where they are the same, above 0 where `right` does
static inline int text_capped_order(const char *left, const char *right, embed_word cap)
{
    const embed_word left_length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = left, .cap = cap);
    const embed_word right_length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = right, .cap = cap);
    const embed_word shorter = (left_length < right_length) ? left_length : right_length;
    const embed_word reach = (shorter < cap) ? (shorter + 1u) : cap;
    const embed_word differs =
        EMBED_CALL(cellul.diff, CatenaFinitaCfg, .src = left, .cap = reach, .other = right, .ci = EMBED_FALSE);
    if (differs >= reach)
    {
        return 0;
    }
    // a byte of a text read as unsigned, and its order as a signed count
    return (int)(unsigned char)left[differs] - (int)(unsigned char)right[differs];
}

// The end of the last run of bytes outside `set` in the `length` bytes at `text`, or 0 where every byte is in `set`.
// The walk jumps from run to run, and the end leaves out the bytes of `set` after that run
static inline embed_word text_end_outside(const char *text, embed_word length, const char *set)
{
    embed_word end = 0u;
    embed_word at = 0u;
    while (at < length)
    {
        const embed_word run =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = &text[at], .cap = length - at, .other = set);
        at += run;
        end = (run != 0u) ? at : end;
        const embed_word inside =
            EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = &text[at], .cap = length - at, .other = set);
        at += inside;
        if ((run == 0u) && (inside == 0u))
        {
            break;
        }
    }
    return end;
}

// the bytes of the path `path` up to and with its last slash of either kind, or 0 where the path names no folder
static inline embed_word text_folder_bytes(const char *path)
{
    const char *const forward =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path, .cap = PLATFORM_TEXT_TO_TERMINATOR, .byte = '/');
    const char *const back =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path, .cap = PLATFORM_TEXT_TO_TERMINATOR, .byte = '\\');
    // a slash lies in the path, at or past its start
    const embed_word past_forward = (forward != EMBED_NULL) ? ((embed_word)(forward - path) + 1u) : 0u;
    const embed_word past_back = (back != EMBED_NULL) ? ((embed_word)(back - path) + 1u) : 0u;
    return (past_forward > past_back) ? past_forward : past_back;
}

// the folder that `path` lies in, into `folder`, which has room for `room`: "." where it names none
static inline void text_folder_of(const char *path, char *folder, embed_word room)
{
    const embed_word bytes = text_folder_bytes(path);
    VerbaLinea line = mmgr_line_over(folder, room);
    mmgr_line_put_max(&line, (bytes != 0u) ? path : ".", (bytes != 0u) ? (bytes - 1u) : 1u);
    (void)mmgr_line_finish(&line);
}

// the file `name` in the folder of the source `source`, which a caller gives as __FILE__, into `path`
static inline void text_beside_source(const char *source, const char *name, char *path, embed_word room)
{
    VerbaLinea line = mmgr_line_over(path, room);
    mmgr_line_put_max(&line, source, text_folder_bytes(source));
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
}

#endif
