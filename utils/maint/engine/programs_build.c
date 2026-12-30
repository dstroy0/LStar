// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// programs_build.c: the programs of LStar built with no command line beside it. The build of each name is that of
// includes/develop/tools/tools.c. The protocol uses the same build. The compilers come from the PATH.
// programs_build.py links this program and starts it.
//
//     programs_build <root of the tree> <folder> <name>...
//
// Each program goes into the folder. Exit 0 where each one built, 1 where one did not, and 2 where the words are not
// these
#include "base/callback_cfg/callback_cfg.h"
#include "base/pool/pool.h"
#include "develop/runs/query_runs.h"
#include "platform/platform.h"
#include "text/text.h"

// the reason of a build that failed, with the output of its compiler
static char s_reason[65536];

int program_main(int count, char **words)
{
    if (count < 4)
    {
        VerbaLinea *const output_line = platform_line_out();
        mmgr_line_put(output_line, "programs_build <root of the tree> <folder> <name>...\n");
        platform_line_out_ended();
        return 2;
    }
    (void)pool_made(POOL_BYTES);
    const QueryPrograms programs = query_on_path();
    int failed = 0;
    for (int at = 3; at < count; at += 1)
    {
        char binary[QUERY_PATH_MAX_LEN];
        VerbaLinea reason = {s_reason, EMBED_SIZEOF(s_reason), 0ULL};
        const int built = EMBED_CALL(query_name_capacity_internal.tool_built_into, QueryNameCapacityCtx,
                                     .root = words[1], .programs = &programs, .name = words[at], .out_text = words[2],
                                     .binary = binary, .capacity = EMBED_SIZEOF(binary), .err_msg = &reason);
        (void)mmgr_line_finish(&reason);
        VerbaLinea *const output_line = platform_line_out();
        mmgr_line_put(output_line, built ? "  built   " : "  FAILED  ");
        mmgr_line_put(output_line, words[at]);
        mmgr_line_put(output_line, built ? "" : ": ");
        mmgr_line_put(output_line, built ? "" : s_reason);
        mmgr_line_ch(output_line, '\n');
        platform_line_out_ended();
        platform_line_flushed();
        failed = built ? failed : 1;
    }
    return failed;
}
