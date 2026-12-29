// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// krs_words_test.c: the test of includes/file_defs/krs/krs_words.c on k-files and tables whose defects and findings
// come from a read by hand.
//
//     utils/test/includes/file_defs/krs/krs_words_test.sh
//
// Each expectation below comes from a read of its input, and not from a run of the tool. Each check has a clean input
// it must pass and a broken one it must catch. A check that catches nothing looks the same as a check that cannot
// catch.
#include "file_defs/krs/krs_words.h"
#include "platform/platform.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

static unsigned int s_failures;

// the operator columns of the test's tables, in their order
static const char *const s_operators[6] = {"<", ">=", "+", "&", "&&", "-"};

// the lines of a table the test writes, each a record of a fixed bound, and the count of them
#define TEST_LINES 16u
#define TEST_LINE_BYTES 512u
static char s_line_bytes[TEST_LINES][TEST_LINE_BYTES];
static const char *s_line[TEST_LINES];
static unsigned int s_lines;
static VerbaLinea s_open;

// the texts a check reads back, each a record of a fixed bound
#define TEST_GOT 32u
static char s_got_bytes[TEST_GOT][TEST_LINE_BYTES];
static const char *s_got[TEST_GOT];

// the line of the next line of the table
static VerbaLinea *line_begun(void)
{
    if (s_lines >= TEST_LINES)
    {
        platform_process_ended(2);
    }
    s_open = mmgr_line_over(s_line_bytes[s_lines], TEST_LINE_BYTES);
    return &s_open;
}

// the line that line_begun began, ended and counted
static void line_ended(void)
{
    (void)mmgr_line_finish(&s_open);
    s_line[s_lines] = s_line_bytes[s_lines];
    s_lines += 1u;
}

// `text` as the next line of the table
static void line_add(const char *text)
{
    mmgr_line_put(line_begun(), text);
    line_ended();
}

// the `got_count` texts at `got` checked against the `count` texts at `wanted`, a failure printed under `label`
static void expect_texts(const char *label, const char *const *got, unsigned long long got_count,
                         const char *const *wanted, unsigned int count)
{
    int same = (got_count == count);
    for (unsigned int at = 0u; same && (at < count); at += 1u)
    {
        same = (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = got[at], .cap = PLATFORM_TEXT_TO_TERMINATOR,
                           .other = wanted[at], .ci = EMBED_FALSE));
    }
    if (same)
    {
        return;
    }
    s_failures += 1u;
    VerbaLinea *const output_line = platform_line_out();
    mmgr_line_put(output_line, "FAIL ");
    mmgr_line_put(output_line, label);
    mmgr_line_put(output_line, ": got");
    for (unsigned long long at = 0ULL; at < got_count; at += 1ULL)
    {
        mmgr_line_put(output_line, " [");
        mmgr_line_put(output_line, got[at]);
        mmgr_line_put(output_line, "]");
    }
    mmgr_line_put(output_line, ", wanted");
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_put(output_line, " [");
        mmgr_line_put(output_line, wanted[at]);
        mmgr_line_put(output_line, "]");
    }
    mmgr_line_ch(output_line, '\n');
    platform_line_out_ended();
}

// the notes of `got` checked against the `count` texts at `wanted`, a failure printed under `label` where they differ
static void expect(const char *label, LngNotes *got, const char *const *wanted, unsigned int count)
{
    unsigned long long size = 0ULL;
    const char *const bytes = lng_notes_bytes(got, &size);
    unsigned int read = 0u;
    for (embed_word at = 0u; at < (embed_word)size;)
    {
        const char *const end = (const char *)EMBED_CALL(memor.chr, MemoriaCfg, .src = &bytes[at],
                                                         .bytes = (embed_word)size - at, .val = '\n');
        // each note ends at a line feed inside the text, at or above `at`
        const embed_word length = (end != EMBED_NULL) ? (embed_word)(end - &bytes[at]) : ((embed_word)size - at);
        if ((read >= TEST_GOT) || (length >= TEST_LINE_BYTES))
        {
            platform_process_ended(2);
        }
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_got_bytes[read], .src = &bytes[at], .bytes = length);
        s_got_bytes[read][length] = '\0';
        s_got[read] = s_got_bytes[read];
        read += 1u;
        at += length + 1u;
    }
    expect_texts(label, s_got, read, wanted, count);
}

// the `got_count` words at `got` checked against the `count` texts at `wanted`, a failure printed under `label`
static void expect_words(const char *label, const LngWord *got, unsigned long long got_count, const char *const *wanted,
                         unsigned int count)
{
    if (got_count > TEST_GOT)
    {
        platform_process_ended(2);
    }
    for (unsigned long long at = 0ULL; at < got_count; at += 1ULL)
    {
        s_got[at] = got[at].text;
    }
    expect_texts(label, s_got, got_count, wanted, count);
}

// the words and the places of `used` checked against `words` and `wheres`, `count` of each, under `label`
static void expect_uses(const char *label, const KrsUses *used, const char *const *words, const char *const *wheres,
                        unsigned int count)
{
    if (used->count > TEST_GOT)
    {
        platform_process_ended(2);
    }
    for (unsigned long long at = 0ULL; at < used->count; at += 1ULL)
    {
        s_got[at] = used->use[at].word.text;
    }
    expect_texts(label, s_got, used->count, words, count);
    for (unsigned long long at = 0ULL; at < used->count; at += 1ULL)
    {
        s_got[at] = used->use[at].where;
    }
    expect_texts(label, s_got, used->count, wheres, count);
}

// `got` checked against `wanted`, a failure printed under `label` where they differ
static void expect_count(const char *label, unsigned int got, unsigned int wanted)
{
    if (got != wanted)
    {
        s_failures += 1u;
        {
            VerbaLinea *const output_line = platform_line_out();
            mmgr_line_put(output_line, "FAIL ");
            mmgr_line_put(output_line, label);
            mmgr_line_put(output_line, ": got ");
            mmgr_line_decimal(output_line, got, 1u);
            mmgr_line_put(output_line, ", wanted ");
            mmgr_line_decimal(output_line, wanted, 1u);
            mmgr_line_ch(output_line, '\n');
            platform_line_out_ended();
        }
    }
}

// the six operator cells of a row, each "1" where `operators`, `count` of them, names its column, put on `line`
static void operator_cells(VerbaLinea *line, const char *const *operators, unsigned int count)
{
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        int marked = 0;
        for (unsigned int one = 0u; one < count; one += 1u)
        {
            marked =
                marked || (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_operators[at],
                                      .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = operators[one], .ci = EMBED_FALSE));
        }
        mmgr_line_put(line, (at == 0u) ? "" : "\t");
        mmgr_line_put(line, marked ? "1" : "");
    }
}

// a row of the transpiler's test table, its operator cells 1 for each of `operators`, `count` of them, apart by tabs
static void blank(const char *word, const char *type, const char *bits, const char *sign, const char *c_type,
                  const char *complement, const char *const *operators, unsigned int count)
{
    VerbaLinea *const line = line_begun();
    mmgr_line_put(line, word);
    mmgr_line_put(line, "\t");
    mmgr_line_put(line, type);
    mmgr_line_put(line, "\t\t\t\t\t\t");
    mmgr_line_put(line, bits);
    mmgr_line_put(line, "\t");
    mmgr_line_put(line, sign);
    mmgr_line_put(line, "\t");
    mmgr_line_put(line, c_type);
    mmgr_line_put(line, "\t");
    mmgr_line_put(line, complement);
    mmgr_line_put(line, "\t");
    operator_cells(line, operators, count);
    line_ended();
}

// the head of the transpiler's test table as the first line
static void head(void)
{
    line_add("word\ttype\tnames\tselected_by_process\tselected_by_step\tselected_by_branch\t"
             "selected_by_fulltrace\tbits\tsigned\tc_type\tcomplement\t<\t>=\t+\t&\t&&\t-");
}

// the lines read as a table into `table`, the defects of its form put into `defects`, and the lines let go
static void table_of(LngTable *table, LngNotes *defects)
{
    lng_table_free(table);
    lng_table_read(s_line, s_lines, table, defects);
    s_lines = 0u;
}

// the clean table: put after a head
static void clean(void)
{
    static const char *const s_below[1] = {"<"};
    static const char *const s_geq[1] = {">="};
    static const char *const s_add[1] = {"+"};
    static const char *const s_and[1] = {"&"};
    head();
    blank("below", "doing", "", "", "", "geq", s_below, 1u);
    blank("geq", "doing", "", "", "", "below", s_geq, 1u);
    blank("add", "doing", "", "", "", "", s_add, 1u);
    blank("and", "doing", "", "", "", "", s_and, 1u);
    blank("word", "thing", "32", "0", "unsigned int", "", EMBED_NULL, 0u);
}

// the head of a transpiler test table with a target column as the first line
static void target_head(void)
{
    line_add("word\ttype\tnames\ttarget\tselected_by_process\tselected_by_step\tselected_by_branch\t"
             "selected_by_fulltrace\tbits\tsigned\tc_type\tcomplement\t<\t>=\t+\t&\t&&\t-");
}

// a row of a transpiler test table with a target column, its operator cells 1 for each of `operators`, `count` of
// them
static void target_row(const char *word, const char *type, const char *target, const char *bits, const char *sign,
                       const char *const *operators, unsigned int count)
{
    VerbaLinea *const line = line_begun();
    mmgr_line_put(line, word);
    mmgr_line_put(line, "\t");
    mmgr_line_put(line, type);
    mmgr_line_put(line, "\t\t");
    mmgr_line_put(line, target);
    mmgr_line_put(line, "\t\t\t\t\t");
    mmgr_line_put(line, bits);
    mmgr_line_put(line, "\t");
    mmgr_line_put(line, sign);
    mmgr_line_put(line, "\t\t\t");
    operator_cells(line, operators, count);
    line_ended();
}

// the use of `word` at `where` written into `use`
static void use_set(KrsUse *use, const char *word, const char *where)
{
    lng_word_set(&use->word, word, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = LNG_WORD_BYTES));
    VerbaLinea where_line = mmgr_line_over(use->where, EMBED_SIZEOF(use->where));
    mmgr_line_put(&where_line, where);
    (void)mmgr_line_finish(&where_line);
}

int program_main(int argc, char **argv)
{
    LngNotes defects = {0};
    LngNotes findings = {0};
    LngTable table = {0};

    {
        LngFew operators;
        krs_c_operators("    {to} = ({left} != 0u) && ({right} << 3u) + {also}[2];\\n", &operators);
        static const char *const s_written[4] = {"!=", "&&", "+", "<<"};
        expect_words("operators of a C text", operators.word, operators.count, s_written, 4u);
        krs_c_operators("    {to} -= {left} & 0xffu;\\n", &operators);
        static const char *const s_compound[2] = {"&", "-"};
        expect_words("a compound assignment is its operator", operators.word, operators.count, s_compound, 2u);
        krs_c_operators("// a + b\\n", &operators);
        expect_words("a note writes nothing", operators.word, operators.count, EMBED_NULL, 0u);
    }

    {
        clean();
        table_of(&table, &defects);
        LngWord name;
        lng_word_set(&name, "word_add", 8u);
        const char *texts[1] = {"    {to} = {left} + {right};\\n"};
        krs_form_findings(&table, &name, texts, 1ULL, &findings);
        expect("a form whose name matches its text", &findings, EMBED_NULL, 0u);
        texts[0] = "    {to} = {left} & {right};\\n";
        krs_form_findings(&table, &name, texts, 1ULL, &findings);
        static const char *const s_wanted[2] = {
            "word_add claims + through add, and its form writes none of it",
            "word_add writes &, which no word of its name claims",
        };
        expect("a form whose name and text disagree", &findings, s_wanted, 2u);
        lng_notes_ended(&findings);
    }

    {
        // a .ksc with lines of its own, a who line and a block of the ruleset's language. The ksc reads its own lines
        // and the ruleset reads the lines of the block. Each line keeps its number. The test has no run. The lines
        // come from a file, as those of lng_check do
        static KfileLines s_file;
        static const char s_lines[] = "channel probe_sm\n"
                                      "who 00000000000000000000000000000000\n"
                                      "__krs__(\n"
                                      "form word_add w = {to} = {left} + {right};\n"
                                      "bank wide 8\n"
                                      ")__krs__\n"
                                      "count probe_sm three 3\n";
        const int read = (argc == 2) && platform_file_written(argv[1], s_lines, EMBED_SIZEOF(s_lines) - 1u) &&
                         kfile_lines_read(&s_file, argv[1]);
        expect_count("the lines of the ksc read from its file", read ? s_file.lines : 0u, 7u);
        KrsUses used = {EMBED_NULL, 0ULL, 0ULL};
        ksc_words_read("x.ksc", &s_file, &used);
        static const char *const s_ksc_words[5] = {"channel", "count", "probe", "sm", "three"};
        static const char *const s_ksc_where[5] = {"x.ksc:1", "x.ksc:7", "x.ksc:1", "x.ksc:1", "x.ksc:7"};
        expect_uses("the ksc reads its own lines", &used, s_ksc_words, s_ksc_where, 5u);
        krs_uses_ended(&used);
        KrsLines found_lines = {EMBED_NULL, EMBED_NULL, 0u};
        krs_lines_read(&s_file, &found_lines);
        static const char *const s_lines_expected[7] = {
            "", "", "", "form word_add w = {to} = {left} + {right};", "bank wide 8", "", ""};
        expect_texts("the ruleset reads the block's lines", found_lines.line, found_lines.count, s_lines_expected, 7u);
        krs_words_read("x.ksc", found_lines.line, found_lines.count, &used);
        static const char *const s_ruleset_words[6] = {"add", "bank", "form", "w", "wide", "word"};
        static const char *const s_ruleset_where[6] = {"x.ksc:4", "x.ksc:5", "x.ksc:4",
                                                       "x.ksc:4", "x.ksc:5", "x.ksc:4"};
        expect_uses("the ruleset reads the block's lines", &used, s_ruleset_words, s_ruleset_where, 6u);
        krs_uses_ended(&used);
        krs_lines_ended(&found_lines);
        kfile_lines_free(&s_file);
    }

    {
        // a word of no target is a word for every file, and a target's word is a word only for a file of that target
        static const char *const s_add[1] = {"+"};
        target_head();
        target_row("add", "doing", "", "", "", s_add, 1u);
        target_row("gate", "doing", "qasm", "", "", EMBED_NULL, 0u);
        target_row("t", "doing", "qasm", "", "", EMBED_NULL, 0u);
        target_row("t", "thing", "qasm", "", "", EMBED_NULL, 0u);
        table_of(&table, &defects);
        expect("a table with targets reads whole", &defects, EMBED_NULL, 0u);
        lng_table_check(&table, LNG_TRANSPILER, &defects);
        expect("one word of two types in a target is no defect", &defects, EMBED_NULL, 0u);
        static KrsUse s_uses[4];
        use_set(&s_uses[0], "add", "x:1");
        use_set(&s_uses[1], "gate", "x:2");
        use_set(&s_uses[2], "nand", "x:3");
        use_set(&s_uses[3], "t", "x:4");
        const KrsUses used = {s_uses, 4ULL, 4ULL};
        krs_used_check(&table, "table/qasm.krs", &used, &defects);
        static const char *const s_own[1] = {"nand is used at x:3 and no table contains it"};
        expect("a file of the target reads its target's words", &defects, s_own, 1u);
        lng_notes_ended(&defects);
        krs_used_check(&table, "table/c.krs", &used, &defects);
        static const char *const s_other[3] = {
            "gate is used at x:2 and no table contains it",
            "nand is used at x:3 and no table contains it",
            "t is used at x:4 and no table contains it",
        };
        expect("a file of another target does not read them", &defects, s_other, 3u);
        lng_notes_ended(&defects);
        lng_table_findings(&table, &findings);
        static const char *const s_two[1] = {"t of qasm is doing meaning no operator and thing meaning no operator"};
        expect("one word of two types in a target", &findings, s_two, 1u);
        lng_notes_ended(&findings);
    }

    lng_table_free(&table);
    {
        VerbaLinea *const output_line = platform_line_out();
        mmgr_line_decimal(output_line, s_failures, 1u);
        mmgr_line_put(output_line, " failures");
        mmgr_line_ch(output_line, '\n');
        platform_line_out_ended();
    }
    return (s_failures != 0u) ? 1 : 0;
}
