// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// interface_sass_probe_cubin.c: a cubin written from text. The probe learns what the part holds by a read of its
// tools. This is the other direction: it puts own instructions of the interface into a cubin that the part will load
// and run. A cubin that the toolchain built serves as the pattern for everything that an ELF carries and no
// instruction states
#include "file_defs/qry/writer/qry_member.h"
#include "platform/platform.h"
#include "transpiler/vendor_bin_layouts/nvidia/cubin_write.h"
#include "transpiler/vendor_bin_layouts/nvidia/sass_assemble.h"
#include "interface_sass_probe.h"
#include "endian/endian.h"
#include "memoria_operor/memoria_operor.h"

// the max bytes a cubin, its code and its text take
#define SASS_CUBIN_BYTES 262144u
#define SASS_CODE_BYTES 65536u
#define SASS_TEXT_BYTES 262144u
#define SASS_EXITS 256u

static unsigned char s_pattern[SASS_CUBIN_BYTES];
static unsigned char s_cubin[SASS_CUBIN_BYTES];
static unsigned char s_code[SASS_CODE_BYTES];
static char s_text[SASS_TEXT_BYTES];
static unsigned int s_exits[SASS_EXITS];

// `path` read whole into `bytes`, which has room for `room` of them. Where the run holds a stream of the file, the
// call reads the stream (qry_member_tool_path). The return is how many the call read, 0 where the read failed
static unsigned long long sass_file_read(const char *path, unsigned char *bytes, unsigned long long room)
{
    char resolved[1024];
    PlatformFile *const file =
        qry_member_tool_path(path, resolved, EMBED_SIZEOF(resolved)) ? platform_file_open(resolved, "rb") : EMBED_NULL;
    if (file == EMBED_NULL)
    {
        {
            VerbaLinea *const output_line = platform_line_out();
            mmgr_line_put(output_line, "  cubin: ");
            mmgr_line_put(output_line, path);
            mmgr_line_put(output_line, " could not be read");
            mmgr_line_ch(output_line, '\n');
            platform_line_out_ended();
        }
        return 0ULL;
    }
    const unsigned long long read = (unsigned long long)platform_file_read_items(bytes, 1u, (embed_word)room, file);
    platform_file_close(file);
    return read;
}

// `size` bytes at `bytes`, written as the file at `path` that a tool reads: a stream in a run, the disk's file with no
// run (qry_member_tool_written). The return is 1, or 0 where the write failed
static int sass_file_write(const char *path, const unsigned char *bytes, unsigned long long size)
{
    char read[1024];
    const int written = (qry_member_tool_written(path, bytes, size, read, EMBED_SIZEOF(read)) != 0ULL);
    if (!written)
    {
        VerbaLinea *const output_line = platform_line_out();
        mmgr_line_put(output_line, "  cubin: ");
        mmgr_line_put(output_line, path);
        mmgr_line_put(output_line, " could not be written");
        mmgr_line_ch(output_line, '\n');
        platform_line_out_ended();
    }
    return written;
}

unsigned int sass_cubin_text(const char *folder, const char *name, char *text, unsigned int room)
{
    char path[1024];
    {
        VerbaLinea buffer_line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&buffer_line, folder);
        mmgr_line_put(&buffer_line, "/");
        mmgr_line_put(&buffer_line, name);
        mmgr_line_put(&buffer_line, ".sass");
        (void)mmgr_line_finish(&buffer_line);
    }
    static unsigned char s_listing[SASS_TEXT_BYTES];
    const unsigned long long listing_size = sass_file_read(path, s_listing, EMBED_SIZEOF(s_listing) - 1u);
    if (listing_size == 0ULL)
    {
        return 0u;
    }
    s_listing[listing_size] = '\0';
    const unsigned int text_size = sass_text_read((const char *)s_listing, "interface_probe", text, room);
    // The text that the listing turned back into goes beside the listing for a reader. A later program reads it on the
    // disk (interface_sass_unprinted.sh). Thus it goes through the run as a file and not as a stream
    {
        VerbaLinea buffer_line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&buffer_line, folder);
        mmgr_line_put(&buffer_line, "/");
        mmgr_line_put(&buffer_line, name);
        mmgr_line_put(&buffer_line, ".text");
        (void)mmgr_line_finish(&buffer_line);
    }
    (void)qry_member_written(path, text, text_size);
    return text_size;
}

int sass_cubin_code(const SassMachine *machine, const char *folder, const char *pattern, const unsigned char *code,
                    unsigned long long code_size, const char *into, const char *kernel)
{
    char path[1024];
    {
        VerbaLinea buffer_line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&buffer_line, folder);
        mmgr_line_put(&buffer_line, "/");
        mmgr_line_put(&buffer_line, pattern);
        mmgr_line_put(&buffer_line, ".cubin");
        (void)mmgr_line_finish(&buffer_line);
    }
    const unsigned long long pattern_size = sass_file_read(path, s_pattern, EMBED_SIZEOF(s_pattern));
    if (pattern_size == 0ULL)
    {
        return 0;
    }
    CubinWrite written;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &written, .bytes = EMBED_SIZEOF(written), .val = 0);
    written.pattern = s_pattern;
    written.pattern_size = pattern_size;
    written.kernel = kernel;
    written.code = code;
    written.code_size = code_size;
    written.registers = cubin_registers_read(s_pattern, pattern_size, kernel);
    written.exit_count = cubin_exits_find(code, code_size, sass_exit_encoding(machine), s_exits, SASS_EXITS);
    written.exits = s_exits;
    unsigned long long size = 0ULL;
    if (!cubin_write(&written, s_cubin, EMBED_SIZEOF(s_cubin), &size))
    {
        return 0;
    }
    {
        VerbaLinea buffer_line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&buffer_line, folder);
        mmgr_line_put(&buffer_line, "/");
        mmgr_line_put(&buffer_line, into);
        mmgr_line_put(&buffer_line, ".cubin");
        (void)mmgr_line_finish(&buffer_line);
    }
    return sass_file_write(path, s_cubin, size);
}

// the reason `reason` that the container of the layout at `layout` is no kernel for a question, printed: 0
static int sass_accepted_refused(const char *layout, const char *reason)
{
    VerbaLinea *const output_line = platform_line_out();
    mmgr_line_put(output_line, "  cubin: the container of ");
    mmgr_line_put(output_line, layout);
    mmgr_line_put(output_line, reason);
    mmgr_line_ch(output_line, '\n');
    platform_line_out_ended();
    return 0;
}

int sass_cubin_accepted(SassMachine *machine, const char *folder, const char *layout, SassListing *listing,
                        char *kernel, unsigned int room)
{
    const unsigned long long size = cubin_pattern_read(layout, s_pattern, EMBED_SIZEOF(s_pattern), kernel, room);
    unsigned long long offset[2];
    unsigned long long length[2];
    if ((size == 0ULL) || (cubin_code_sections(s_pattern, size, offset, length, 2u) != 1u))
    {
        return sass_accepted_refused(layout, " does not hold the code of one kernel alone");
    }
    if (((length[0] % 16ULL) != 0ULL) || ((length[0] / 16ULL) > SASS_LISTING_LIMIT))
    {
        return sass_accepted_refused(layout, " holds a kernel whose size does not go in a listing");
    }
    const unsigned char *const code = &s_pattern[offset[0]];
    // Explicit cast keeps the count that the check above holds to the limit of a listing
    listing->count = (unsigned int)(length[0] / 16ULL);
    for (unsigned int number = 0u; number < listing->count; number += 1u)
    {
        SassInstruction *const instruction = &listing->instructions[number];
        instruction->address = 16ULL * number;
        instruction->text[0] = '\0';
        instruction->low =
            EMBED_CALL(parva_extremitas.rd, EndianCfg, .src = &code[16u * number], .width = MMGR_ENDIAN_64);
        instruction->high =
            EMBED_CALL(parva_extremitas.rd, EndianCfg, .src = &code[(16u * number) + 8u], .width = MMGR_ENDIAN_64);
    }
    const unsigned int endings = cubin_exits_read(s_pattern, size, kernel, s_exits, SASS_EXITS);
    if (sass_machine_places_take(machine, code, listing->count, s_exits, endings, "EXIT") != listing->count)
    {
        return sass_accepted_refused(layout, " holds more places than the machine has room for");
    }
    char path[1024];
    {
        VerbaLinea buffer_line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&buffer_line, folder);
        mmgr_line_put(&buffer_line, "/" SASS_ACCEPTED ".cubin");
        (void)mmgr_line_finish(&buffer_line);
    }
    if (!sass_file_write(path, s_pattern, size))
    {
        return 0;
    }
    {
        VerbaLinea buffer_line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&buffer_line, folder);
        mmgr_line_put(&buffer_line, "/gate/");
        mmgr_line_put(&buffer_line, machine->part);
        mmgr_line_put(&buffer_line, ".khw");
        (void)mmgr_line_finish(&buffer_line);
    }
    return sass_machine_write(machine, path);
}

int sass_cubin_kernel(const SassMachine *machine, const char *folder, const char *pattern, const char *text,
                      const char *into, const char *kernel)
{
    const unsigned int instructions =
        sass_assemble_lines(machine, text, SASS_CONTROL_SAFE, s_code, EMBED_SIZEOF(s_code));
    if (instructions == 0u)
    {
        VerbaLinea *const output_line = platform_line_out();
        mmgr_line_put(output_line, "  cubin: ");
        mmgr_line_put(output_line, into);
        mmgr_line_put(output_line, " assembled nothing");
        mmgr_line_ch(output_line, '\n');
        platform_line_out_ended();
        return 0;
    }
    return sass_cubin_code(machine, folder, pattern, s_code, 16ULL * instructions, into, kernel);
}

int sass_cubin_from_text(const SassMachine *machine, const char *folder, const char *pattern, const char *text,
                         const char *into)
{
    return sass_cubin_kernel(machine, folder, pattern, text, into, "interface_probe");
}

int sass_cubin_round(const SassMachine *machine, const char *folder, const char *name)
{
    char into[256];
    {
        VerbaLinea buffer_line = mmgr_line_over(into, EMBED_SIZEOF(into));
        mmgr_line_put(&buffer_line, name);
        mmgr_line_put(&buffer_line, "_written");
        (void)mmgr_line_finish(&buffer_line);
    }
    return (sass_cubin_text(folder, name, s_text, EMBED_SIZEOF(s_text)) != 0u) &&
           sass_cubin_from_text(machine, folder, name, s_text, into);
}

int sass_cubin_lane_into(const SassMachine *machine, const char *folder, const char *text, const char *into)
{
    return sass_cubin_kernel(machine, folder, "resident", text, into, "cycle_lane");
}
