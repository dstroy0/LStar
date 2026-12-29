// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// krs_words_check.c: the words of the k-files against two tables (krs_words.h). One holds the words of the transpiler,
// and one holds the words of a ruleset. krs_words_check.sh runs it from the top of the tree.
//
//     includes/file_defs/krs/krs_words_check.sh
//
// The check prints each defect, and the run exits 1 where it finds one. A finding does not fail the run. The run exits
// 2 where it cannot read a table or the schema, or where a text passes the bound of its record
#include "base/error_frame/error_note.h"
#include "deps/verto/src/lng/lng_internal.h"
#include "file_defs/krs/krs_words.h"
#include "file_defs/qry/writer/qry_member.h"

#define WORDS_TRANSPILER "deps/verto/src/lng/transpiler_lng.tsv"
#define WORDS_RULESETS "includes/file_defs/krs/krs_lng.tsv"
#define WORDS_SCHEMA "deps/orior/src/cu/transpiler/rmc/machine_ir_types.h"
#define WORDS_FORMS "deps/base/includes/file_defs/table/cu.krs"

static KfileLines s_file;

// the file at `path` read into s_file, or the run ended where it contains no line
static void words_file_read(const char *path)
{
    if (!kfile_lines_read(&s_file, path) || (s_file.lines == 0u))
    {
        {
            EngineNote engine_note;
            engine_note_begun(&engine_note);
            mmgr_line_put(&engine_note.line, "krs_words_check: ");
            mmgr_line_put(&engine_note.line, path);
            mmgr_line_put(&engine_note.line, " could not be read");
            mmgr_line_ch(&engine_note.line, '\n');
            engine_note_written(&engine_note);
        }
        platform_process_ended(2);
    }
}

// every line of `file`, read from `path`, copied into `lines` (kfile_lines_table), or the run ended where a line does
// not read. The caller frees `lines` before its function returns
static void words_lines(KfileLines *file, const char *path, KfileLineTable *lines)
{
    if (!kfile_lines_table(file, lines))
    {
        {
            EngineNote engine_note;
            engine_note_begun(&engine_note);
            mmgr_line_put(&engine_note.line, "krs_words_check: the lines of ");
            mmgr_line_put(&engine_note.line, path);
            mmgr_line_put(&engine_note.line, " could not be read");
            mmgr_line_ch(&engine_note.line, '\n');
            engine_note_written(&engine_note);
        }
        platform_process_ended(2);
    }
}

// The table at `path` read into `table`. The rows of the table at `rest` go after its own where `rest` is not
// EMBED_NULL. The two have one head. The defects of their form go into `defects`
static void words_table(const char *path, const char *rest, LngTable *table, LngNotes *defects)
{
    KfileLineTable lines = {0};
    words_file_read(path);
    words_lines(&s_file, path, &lines);
    KfileLineTable more = {0};
    if (rest != EMBED_NULL)
    {
        words_file_read(rest);
        words_lines(&s_file, rest, &more);
    }
    const char **const line = (const char **)lng_taken(
        platform_cell_taken(((embed_word)lines.lines + more.lines + 1u) * EMBED_SIZEOF(const char *),
                            platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < lines.lines; at += 1u)
    {
        line[count] = lines.line[at];
        count += 1u;
    }
    // the head of the second table is the head of the first
    for (unsigned int at = 1u; at < more.lines; at += 1u)
    {
        line[count] = more.line[at];
        count += 1u;
    }
    lng_table_read(line, count, table, defects);
    platform_cell_released((void *)line, platform_place_g_program_owner);
    kfile_line_table_free(&more);
    kfile_line_table_free(&lines);
}

// The words of one file, `file_used`, against `table` for the file at `path`, each defect put into `defects`. Then
// each word goes onto `tree`, the tree's words, a line each. Last, `file_used` gives its cell back
static void words_file_checked(const LngTable *table, const char *path, KrsUses *file_used, PlatformText *tree,
                               LngNotes *defects)
{
    krs_used_check(table, path, file_used, defects);
    for (unsigned long long at = 0ULL; at < file_used->count; at += 1ULL)
    {
        mmgr_line_put(&tree->line, file_used->use[at].word.text);
        mmgr_line_ch(&tree->line, '\n');
    }
    krs_uses_ended(file_used);
}

// The form names the schema in s_file lists, into `names` where it is not EMBED_NULL, in the order of the schema. The
// answer is their count
static unsigned long long words_schema_names(LngWord *names)
{
    unsigned long long count = 0ULL;
    KfileLinesWalk walk = {0};
    for (unsigned int line = 0u; line < s_file.lines; line += 1u)
    {
        const char *const text_line = kfile_lines_line(&s_file, &walk, line);
        count += krs_schema_forms((text_line != EMBED_NULL) ? text_line : "",
                                  (names != EMBED_NULL) ? &names[count] : EMBED_NULL);
    }
    kfile_lines_walk_end(&walk);
    return count;
}

// every word of the `count` schema names at `names`, used at the schema's name, counted or put in `used`
static void words_schema_uses(const LngWord *names, unsigned long long count, KrsUses *used)
{
    for (unsigned long long name = 0ULL; name < count; name += 1ULL)
    {
        LngFew words;
        words.count = 0u;
        lng_words_of(names[name].text, &words);
        char where[KRS_WHERE_BYTES];
        VerbaLinea where_line = mmgr_line_over(where, EMBED_SIZEOF(where));
        mmgr_line_put(&where_line, WORDS_SCHEMA);
        mmgr_line_put(&where_line, " ");
        mmgr_line_put(&where_line, names[name].text);
        lng_word_kept(&where_line);
        for (unsigned int word = 0u; word < words.count; word += 1u)
        {
            krs_uses_put(
                used, words.word[word].text,
                EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = words.word[word].text, .cap = EMBED_SIZEOF(LngWord)),
                where);
        }
    }
}

// The name of a form of cu.krs, the line `text`, into `name` where it is not EMBED_NULL. A form's line starts with
// `form ` and holds an `=`. The answer is the text past that `=`, or EMBED_NULL where the line is no form
static const char *words_form_line(const char *text, LngWord *name)
{
    const char *const equals =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text, .cap = PLATFORM_TEXT_TO_TERMINATOR, .byte = '=');
    if ((!EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = text, .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = "form ",
                     .ci = EMBED_FALSE)) ||
        (equals == EMBED_NULL))
    {
        return EMBED_NULL;
    }
    const char *const named = text + 5; // NOSONAR
    const embed_word space = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = named, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                        .other = " \t\v\f\r\x1c\x1d\x1e\x1f");
    const embed_word length = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = &named[space],
                                         .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = " \t\v\f\r\x1c\x1d\x1e\x1f=");
    if ((&named[space] >= equals) || (length == 0u))
    {
        return EMBED_NULL;
    }
    if (name != EMBED_NULL)
    {
        lng_word_set(name, &named[space], length);
    }
    return equals + 1;
}

// the notes of `notes`, each on its own line of the output stream after `mark`
static void words_notes_said(LngNotes *notes, const char *mark)
{
    unsigned long long size = 0ULL;
    const char *const bytes = lng_notes_bytes(notes, &size);
    // the notes are at most LNG_NOTES_MAX bytes, which an embed_word counts
    embed_word at = 0u;
    while (at < (embed_word)size)
    {
        const char *const end = (const char *)EMBED_CALL(memor.chr, MemoriaCfg, .src = &bytes[at],
                                                         .bytes = (embed_word)size - at, .val = '\n');
        // each note ends at a line feed inside the text, at or above `at`
        const embed_word length = (end != EMBED_NULL) ? (embed_word)(end - &bytes[at]) : ((embed_word)size - at);
        VerbaLinea *const output_line = platform_line_out();
        mmgr_line_put(output_line, mark);
        mmgr_line_put_n(output_line, &bytes[at], length);
        mmgr_line_ch(output_line, '\n');
        platform_line_out_ended();
        at += length + 1u;
    }
}

// The words of `tree`, a line each, into a set in one cell of the temporary tier. The call counts the lines by the
// jumps between their line feeds, then takes the cell once at that count
static void words_tree_settled(PlatformText *tree, LngWords *words)
{
    const char *const bytes = platform_text_bytes(tree);
    if (bytes == EMBED_NULL)
    {
        lng_refused("the pool gave no cell for the words of the tree");
    }
    // the words are at most LNG_NOTES_MAX bytes, which an embed_word counts
    const embed_word size = (embed_word)platform_text_size(tree);
    unsigned long long count = 0ULL;
    for (embed_word at = 0u; at < size;)
    {
        const char *const end =
            (const char *)EMBED_CALL(memor.chr, MemoriaCfg, .src = &bytes[at], .bytes = size - at, .val = '\n');
        // each word ends at a line feed inside the text, at or above `at`
        at = (end != EMBED_NULL) ? ((embed_word)(end - bytes) + 1u) : size;
        count += 1ULL;
    }
    words->word = lng_words_taken(count);
    unsigned long long filled = 0ULL;
    for (embed_word at = 0u; at < size;)
    {
        const char *const end =
            (const char *)EMBED_CALL(memor.chr, MemoriaCfg, .src = &bytes[at], .bytes = size - at, .val = '\n');
        const embed_word length = (end != EMBED_NULL) ? (embed_word)(end - &bytes[at]) : (size - at);
        lng_word_set(&words->word[filled], &bytes[at], length);
        filled += 1ULL;
        at += length + 1u;
    }
    words->count = lng_words_settled(words->word, filled);
}

int program_main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    LngNotes defects = {0};
    LngNotes findings = {0};
    LngTable table = {0};
    words_table(WORDS_TRANSPILER, WORDS_RULESETS, &table, &defects);

    // Every word of the tree, a line each. The text grows across every file and lasts to the end of the run: the
    // movable tier. The check reads the words of each file against the rows with no target and the rows of the
    // target of that file
    PlatformText tree;
    platform_text_begun(&tree, LNG_NOTES_MAX, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    words_file_read(WORDS_SCHEMA);
    const unsigned long long name_count = words_schema_names(EMBED_NULL);
    LngWord *const used_names = lng_words_taken(name_count);
    (void)words_schema_names(used_names);
    KrsUses file_used = {EMBED_NULL, 0ULL, 0ULL};
    words_schema_uses(used_names, name_count, &file_used);
    krs_uses_taken(&file_used);
    words_schema_uses(used_names, name_count, &file_used);
    krs_uses_settled(&file_used);
    words_file_checked(&table, "", &file_used, &tree, &defects);
    static const char *const s_folders[5] = {"src", "includes", "deps/orior/src", "deps/verto/src/lng",
                                             "deps/base/includes/file_defs"};
    static const char *const s_suffixes[4] = {".krs", ".ksc", ".kdm", "_lng.tsv"};
    LngPaths found[4];
    lng_files_ending(s_folders, 5u, s_suffixes, 4u, found);
    const LngPaths rulesets = found[0];
    const LngPaths kscs = found[1];
    const LngPaths kdms = found[2];
    for (unsigned long long at = 0ULL; at < rulesets.count; at += 1ULL)
    {
        const char *const path = rulesets.path[at].text;
        kfile_lines_read(&s_file, path);
        KfileLineTable lines = {0};
        words_lines(&s_file, path, &lines);
        krs_words_read(path, lines.line, lines.lines, &file_used);
        kfile_line_table_free(&lines);
        words_file_checked(&table, path, &file_used, &tree, &defects);
    }
    for (unsigned long long at = 0ULL; at < kscs.count; at += 1ULL)
    {
        const char *const path = kscs.path[at].text;
        kfile_lines_read(&s_file, path);
        ksc_words_read(path, &s_file, &file_used);
        words_file_checked(&table, path, &file_used, &tree, &defects);
    }
    for (unsigned long long at = 0ULL; at < (kscs.count + kdms.count); at += 1ULL)
    {
        const char *const path = (at < kscs.count) ? kscs.path[at].text : kdms.path[at - kscs.count].text;
        KrsLines lines = {EMBED_NULL, EMBED_NULL, 0u};
        kfile_lines_read(&s_file, path);
        krs_lines_read(&s_file, &lines);
        krs_words_read(path, lines.line, lines.count, &file_used);
        words_file_checked(&table, path, &file_used, &tree, &defects);
        krs_lines_ended(&lines);
    }

    // each bridge word that a row of a target table gives is a use of that transpiler word
    for (unsigned long long at = 0ULL; at < found[3].count; at += 1ULL)
    {
        LngTable target = {0};
        words_table(found[3].path[at].text, EMBED_NULL, &target, &defects);
        for (unsigned int row = 0u; row < target.rows; row += 1u)
        {
            const char *const bridge = lng_cell(&target, row, "transpiler");
            if ((bridge != EMBED_NULL) && (bridge[0] != '\0'))
            {
                mmgr_line_put(&tree.line, bridge);
                mmgr_line_ch(&tree.line, '\n');
            }
        }
        lng_table_free(&target);
    }

    // each name the schema lists, between two underscores, for a search that finds only a whole word in it
    LngWord *const names = lng_words_taken(name_count);
    for (unsigned long long at = 0ULL; at < name_count; at += 1ULL)
    {
        VerbaLinea marked_line = mmgr_line_over(names[at].text, EMBED_SIZEOF(names[at].text));
        mmgr_line_put(&marked_line, "_");
        mmgr_line_put(&marked_line, used_names[at].text);
        mmgr_line_put(&marked_line, "_");
        lng_word_kept(&marked_line);
    }
    const unsigned long long names_count = lng_words_settled(names, name_count);
    LngWords used = {EMBED_NULL, 0ULL};
    words_tree_settled(&tree, &used);
    for (unsigned int row = 0u; row < table.rows; row += 1u)
    {
        const char *const word = lng_cell_or_none(&table, row, "word");
        const char *const type = lng_cell_or_none(&table, row, "type");
        const int naming = (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = type, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                       .other = "thing", .ci = EMBED_FALSE)) ||
                           (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = type, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                       .other = "doing", .ci = EMBED_FALSE)) ||
                           (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = type, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                       .other = "gluing", .ci = EMBED_FALSE));
        int named = lng_words_has(used.word, used.count, word);
        if (!naming || named)
        {
            continue;
        }
        LngWord marked;
        VerbaLinea marked_line = mmgr_line_over(marked.text, EMBED_SIZEOF(marked.text));
        mmgr_line_put(&marked_line, "_");
        mmgr_line_put(&marked_line, word);
        mmgr_line_put(&marked_line, "_");
        lng_word_kept(&marked_line);
        for (unsigned long long at = 0ULL; (at < names_count) && !named; at += 1ULL)
        {
            named = (EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = names[at].text, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                .other = marked.text, .other_cap = PLATFORM_TEXT_TO_TERMINATOR,
                                .ci = EMBED_FALSE) != EMBED_NULL);
        }
        if (!named)
        {
            VerbaLinea *const note = lng_note_line(&findings);
            mmgr_line_put(note, word);
            mmgr_line_put(note, " is a ");
            mmgr_line_put(note, type);
            mmgr_line_put(note, " word nothing in the tree uses");
            lng_note_ended(&findings);
        }
    }

    // the forms of cu.krs, each its name and its text, counted, then taken once and filled
    words_file_read(WORDS_FORMS);
    KfileLineTable form_lines = {0};
    words_lines(&s_file, WORDS_FORMS, &form_lines);
    unsigned long long form_count = 0ULL;
    for (unsigned int line = 0u; line < form_lines.lines; line += 1u)
    {
        form_count += (words_form_line(form_lines.line[line], EMBED_NULL) != EMBED_NULL) ? 1ULL : 0ULL;
    }
    LngWord *const form_names = lng_words_taken(form_count);
    const char **const form_texts = (const char **)lng_taken(platform_cell_taken(
        (form_count + 1ULL) * EMBED_SIZEOF(const char *), platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    unsigned long long forms = 0ULL;
    for (unsigned int line = 0u; line < form_lines.lines; line += 1u)
    {
        const char *const text = words_form_line(form_lines.line[line], &form_names[forms]);
        if (text != EMBED_NULL)
        {
            form_texts[forms] = text;
            forms += 1ULL;
        }
    }
    krs_form_findings(&table, form_names, form_texts, forms, &findings);

    words_notes_said(&defects, "defect: ");
    words_notes_said(&findings, "finding: ");
    {
        VerbaLinea *const output_line = platform_line_out();
        mmgr_line_decimal(output_line, defects.count, 1u);
        mmgr_line_put(output_line, " defects, ");
        mmgr_line_decimal(output_line, findings.count, 1u);
        mmgr_line_put(output_line, " findings, ");
        mmgr_line_decimal(output_line, table.rows, 1u);
        mmgr_line_put(output_line, " words, ");
        mmgr_line_decimal(output_line, rulesets.count + kscs.count + kdms.count, 1u);
        mmgr_line_put(output_line, " k-files");
        mmgr_line_ch(output_line, '\n');
        platform_line_out_ended();
    }
    const int failed = (defects.count != 0ULL);
    platform_cell_released((void *)form_texts, platform_place_g_program_owner);
    platform_cell_released(form_names, platform_place_g_program_owner);
    kfile_line_table_free(&form_lines);
    lng_words_ended(&used);
    platform_cell_released(names, platform_place_g_program_owner);
    for (unsigned int suffix = 0u; suffix < 4u; suffix += 1u)
    {
        lng_paths_ended(&found[suffix]);
    }
    platform_cell_released(used_names, platform_place_g_program_owner);
    platform_text_ended(&tree);
    lng_table_free(&table);
    lng_notes_ended(&findings);
    lng_notes_ended(&defects);
    kfile_lines_free(&s_file);
    return failed ? 1 : 0;
}
