// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// krs_words.c: the words of the rulesets and of the other k-files read, and checked against the table of the
// transpiler's words (krs_words.h)
#include "file_defs/krs/krs_words.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "deps/verto/src/lng/lng_internal.h"
#include "file_defs/klang/klang.h"
#include "file_defs/qry/writer/qry_member.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "text/parsers/who.h"
#include "verba_scribo/verba_scribo.h"

// each operator a table names apart and the operator C writes for it
#define KRS_FAMILY 9u
// the operators the check reads in the text of a form
#define KRS_CHECKED 21u

static const char *const s_krs_family[KRS_FAMILY][2] = {{"==0", "=="}, {"!=0", "!="}, {"<0", "<"},
                                                        {"-x", "-"},   {"~x", "~"},   {"!x", "!"},
                                                        {"?:", "?"},   {"*p", "*"},   {"*p=", "="}};

static const char *const s_krs_checked[KRS_CHECKED] = {"+",  "-", "*",  "/",  "%",  "&",  "|",  "^", "<<", ">>", "<",
                                                       "<=", ">", ">=", "==", "!=", "&&", "||", "~", "!",  "?"};

// C's punctuators, the longest first where one begins another
static const char *const s_punctuators[] = {"<<=", ">>=", "&&", "||", "<<", ">>", "<=", ">=", "==", "!=", "+=", "-=",
                                            "*=",  "/=",  "%=", "&=", "|=", "^=", "->", "++", "--", "+",  "-",  "*",
                                            "/",   "%",   "&",  "|",  "^",  "<",  ">",  "=",  "!",  "~",  "?",  ":",
                                            "(",   ")",   "[",  "]",  "{",  "}",  ";",  ",",  "."};
// the count of the punctuators, from the table, which holds no empty entry
#define KRS_PUNCTUATORS ((unsigned int)(EMBED_SIZEOF(s_punctuators) / EMBED_SIZEOF(s_punctuators[0])))

// the characters Python's split takes as space
static const char s_space[] = " \t\n\r\v\f\x1c\x1d\x1e\x1f";

// the characters of a name the rulesets write
static const char s_lower[] = "abcdefghijklmnopqrstuvwxyz_";

// ---- uses ----

void krs_uses_put(KrsUses *used, const char *word, embed_word length, const char *where)
{
    if (used->use == EMBED_NULL)
    {
        used->count += 1ULL;
        return;
    }
    if (used->count >= used->room)
    {
        lng_refused("a walk of a file gives more uses than its count");
    }
    KrsUse *const use = &used->use[used->count];
    lng_word_set(&use->word, word, length);
    const embed_word where_length =
        EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = where, .cap = PLATFORM_TEXT_TO_TERMINATOR);
    if (where_length >= EMBED_SIZEOF(use->where))
    {
        lng_refused("the place of a use passes KRS_WHERE_BYTES");
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = use->where, .src = where, .bytes = where_length + 1u);
    used->count += 1ULL;
}

void krs_uses_taken(KrsUses *used)
{
    used->room = used->count;
    used->use = (KrsUse *)lng_taken(platform_cell_taken((used->room + 1ULL) * EMBED_SIZEOF(KrsUse),
                                                        platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    used->count = 0ULL;
}

// the order of two uses as their words order, for a sort that keeps the order of two uses of one word
static int krs_use_order(const void *left, const void *right)
{
    return lng_text_order(((const KrsUse *)left)->word.text, ((const KrsUse *)right)->word.text,
                          PLATFORM_TEXT_TO_TERMINATOR);
}

void krs_uses_settled(KrsUses *used)
{
    lng_sorted(used->use, used->count, EMBED_SIZEOF(KrsUse), krs_use_order);
    unsigned long long retained = 0ULL;
    for (unsigned long long at = 0ULL; at < used->count; at += 1ULL)
    {
        if ((retained == 0ULL) || (krs_use_order(&used->use[retained - 1ULL], &used->use[at]) != 0))
        {
            used->use[retained] = used->use[at];
            retained += 1ULL;
        }
    }
    used->count = retained;
}

void krs_uses_ended(KrsUses *used)
{
    platform_cell_released(used->use, platform_place_g_program_owner);
    used->use = EMBED_NULL;
    used->count = 0ULL;
    used->room = 0ULL;
}

void krs_lines_ended(KrsLines *lines)
{
    platform_cell_released(lines->text, platform_place_g_program_owner);
    platform_cell_released((void *)lines->line, platform_place_g_program_owner);
    lines->text = EMBED_NULL;
    lines->line = EMBED_NULL;
    lines->count = 0u;
}

// ---- the words of the tree ----

unsigned long long krs_schema_forms(const char *text, LngWord *names)
{
    static const char s_form[] = "form_(";
    unsigned long long count = 0ULL;
    const char *at = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = text, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                .other = s_form, .other_cap = PLATFORM_TEXT_TO_TERMINATOR, .ci = EMBED_FALSE);
    while (at != EMBED_NULL)
    {
        const char *const upper = at + (EMBED_SIZEOF(s_form) - 1u);
        const embed_word uppers =
            EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = upper, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                       .other = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_");
        const char *next = at + 1;
        if ((uppers != 0u) && (lng_text_order(&upper[uppers], ", \"", (embed_word)(3u)) == 0))
        {
            const char *const name = &upper[uppers + 3u];
            const embed_word length =
                EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = name, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                           .other = "abcdefghijklmnopqrstuvwxyz0123456789_");
            if ((length != 0u) && (name[length] == '"'))
            {
                if (names != EMBED_NULL)
                {
                    lng_word_set(&names[count], name, length);
                }
                count += 1ULL;
                next = &name[length + 1u];
            }
        }
        at = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = next, .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = s_form,
                        .other_cap = PLATFORM_TEXT_TO_TERMINATOR, .ci = EMBED_FALSE);
    }
    return count;
}

// 1 where a name in braces, `{name}` or `{name:<digits>}`, starts at `at` of `text`, with the name's start and length
// and the place past the braces
static int krs_braced_at(const char *text, embed_word at, embed_word *name, embed_word *length, embed_word *past)
{
    if (text[at] != '{')
    {
        return 0;
    }
    const embed_word characters = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = &text[at + 1u],
                                             .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = s_lower);
    if (characters == 0u)
    {
        return 0;
    }
    embed_word end = at + 1u + characters;
    if (text[end] == ':')
    {
        const embed_word digits = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = &text[end + 1u],
                                             .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = "0123456789");
        end = ((digits != 0u) && (text[end + 1u + digits] == '}')) ? (end + 1u + digits) : end;
    }
    if (text[end] != '}')
    {
        return 0;
    }
    *name = at + 1u;
    *length = characters;
    *past = end + 1u;
    return 1;
}

// The names a token of a construct body uses, put after the words of `names`. They are the token where it is a
// name, or each name in braces in it. The walk jumps from one open brace to the next
static void krs_braced_names(const char *token, LngFew *names)
{
    const embed_word whole = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = token, .cap = PLATFORM_TEXT_TO_TERMINATOR);
    if ((whole != 0u) && (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = token, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                     .other = s_lower) == whole))
    {
        lng_few_add(names, token, whole);
        return;
    }
    const char *brace =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = token, .cap = PLATFORM_TEXT_TO_TERMINATOR, .byte = '{');
    while (brace != EMBED_NULL)
    {
        embed_word name = 0u;
        embed_word length = 0u;
        embed_word past = 0u;
        // the brace lies inside the token, at or above its start
        const embed_word at = (embed_word)(brace - token);
        const int braced = krs_braced_at(token, at, &name, &length, &past);
        if (braced)
        {
            lng_few_add(names, &token[name], length);
        }
        const embed_word next = braced ? past : (at + 1u);
        brace = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = &token[next], .cap = PLATFORM_TEXT_TO_TERMINATOR,
                           .byte = '{');
    }
}

// The next word of the `length` characters at `text`, apart by space, from the place `at`, into `token`. The place
// moves past the word. The answer is 1, or 0 where no word stays
static int krs_token_next(const char *text, embed_word length, embed_word *at, LngWord *token)
{
    if (*at < length)
    {
        *at += EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = &text[*at], .cap = length - *at, .other = s_space);
    }
    if (*at >= length)
    {
        return 0;
    }
    const embed_word word =
        EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = &text[*at], .cap = length - *at, .other = s_space);
    if (word == 0u)
    {
        return 0;
    }
    lng_word_set(token, &text[*at], word);
    *at += word;
    return 1;
}

// every word of `name` used at `where`, counted or put in `used`
static void krs_use(KrsUses *used, const char *name, const char *where)
{
    LngFew words;
    words.count = 0u;
    lng_words_of(name, &words);
    for (unsigned int at = 0u; at < words.count; at += 1u)
    {
        krs_uses_put(used, words.word[at].text,
                     EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = words.word[at].text, .cap = EMBED_SIZEOF(LngWord)),
                     where);
    }
}

// the place of line `number` of the file at `path`, into `where`
static void krs_where(const char *path, unsigned int number, char *where, embed_word capacity)
{
    VerbaLinea where_line = mmgr_line_over(where, capacity);
    mmgr_line_put(&where_line, path);
    mmgr_line_put(&where_line, ":");
    mmgr_line_decimal(&where_line, number, 1u);
    lng_word_kept(&where_line);
}

// every use of a word of a ruleset at `path`, `lines` of its lines at `line`, counted or put in `used`
static void krs_walk(const char *path, const char *const *line, unsigned int lines, KrsUses *used)
{
    int inside = 0;
    for (unsigned int number = 1u; number <= lines; number += 1u)
    {
        const char *const text = line[number - 1u];
        if ((text[0] == '\0') || (text[0] == '#'))
        {
            continue;
        }
        // the walk steps from one token of the line to the next and keeps only the first and the one it reads
        embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = PLATFORM_TEXT_TO_TERMINATOR);
        embed_word place = 0u;
        LngWord first;
        LngWord token;
        if (!krs_token_next(text, length, &place, &first))
        {
            continue;
        }
        static const char *const s_written[3] = {"form", "err", "nop"};
        if (lng_one_of(first.text, s_written, 3u))
        {
            // a form's text, after its first `=`, is no word of the ruleset
            length = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                .other = "=");
        }
        char where[KRS_WHERE_BYTES];
        krs_where(path, number, where, EMBED_SIZEOF(where));
        if (inside && (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = first.text, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                   .other = "end", .ci = EMBED_FALSE)))
        {
            krs_use(used, first.text, where);
            while (krs_token_next(text, length, &place, &token))
            {
                LngFew names;
                names.count = 0u;
                krs_braced_names(token.text, &names);
                for (unsigned int name = 0u; name < names.count; name += 1u)
                {
                    krs_use(used, names.word[name].text, where);
                }
            }
            continue;
        }
        krs_use(used, first.text, where);
        static const char *const s_naming[4] = {"form", "err", "nop", "construct"};
        static const char *const s_named[3] = {"bank", "fixed", "header"};
        if (lng_one_of(first.text, s_naming, 4u))
        {
            while (krs_token_next(text, length, &place, &token))
            {
                krs_use(used, token.text, where);
            }
        }
        else if (lng_one_of(first.text, s_named, 3u) && krs_token_next(text, length, &place, &token))
        {
            krs_use(used, token.text, where);
        }
        inside = (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = first.text, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                             .other = "construct", .ci = EMBED_FALSE)) ||
                 (inside && (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = first.text,
                                         .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = "end", .ci = EMBED_FALSE)));
    }
}

void krs_words_read(const char *path, const char *const *line, unsigned int lines, KrsUses *used)
{
    krs_walk(path, line, lines, used);
    krs_uses_taken(used);
    krs_walk(path, line, lines, used);
    krs_uses_settled(used);
}

// the two cells of `lines` taken for `count` lines of `bytes` bytes at most, each line's terminator among them
static void krs_lines_taken(KrsLines *lines, unsigned int count, embed_word bytes)
{
    lines->text =
        (char *)lng_taken(platform_cell_taken(bytes + 1u, platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    lines->line =
        (const char **)lng_taken(platform_cell_taken(((embed_word)count + 1u) * EMBED_SIZEOF(const char *),
                                                     platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    lines->count = count;
}

// the `length` bytes at `from` put into the texts of `lines` at `*at`, and `*at` past them
static void krs_part_put(KrsLines *lines, embed_word capacity, embed_word *at, const char *from, embed_word length)
{
    *at = verba_textus.put_n(
        &(VerbaTextusCfg){.out = lines->text, .cap = capacity, .at = *at, .text = from, .text_len = length});
}

// Each line of `file` cut at the blocks of the ruleset's language (klang.h). The part of a line in the text of a
// block goes into `inside`. The part outside every block goes into `outside`, and a block's opener and closer are
// part of the block. Each of the two that is not EMBED_NULL gets one text for each line, and "" where the line has no
// such part. The two give back their cells through krs_lines_ended
static void krs_block_parts(KfileLines *file, KrsLines *inside, KrsLines *outside)
{
    // the lines joined, each ended by a newline, and where each starts. The entry past the last line is where the
    // text ends
    static char s_text_bytes[QRY_WRITER_RING_BYTES / 2ULL];
    embed_word length = 0u;
    embed_word *const starts =
        (embed_word *)lng_taken(platform_cell_cleared((embed_word)file->lines + 1u, EMBED_SIZEOF(embed_word),
                                                      platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    KfileLinesWalk walk = {0};
    for (unsigned int at = 0u; at < file->lines; at += 1u)
    {
        const char *const line = kfile_lines_line(file, &walk, at);
        if (line == EMBED_NULL)
        {
            lng_refused("a line of the file passes KFILE_LINE_BYTES");
        }
        starts[at] = length;
        length = verba_textus.put(
            &(VerbaTextusCfg){.out = s_text_bytes, .cap = EMBED_SIZEOF(s_text_bytes), .at = length, .text = line});
        length = verba_littera.ch(
            &(VerbaLitteraCfg){.out = s_text_bytes, .cap = EMBED_SIZEOF(s_text_bytes), .at = length, .ch = '\n'});
    }
    kfile_lines_walk_end(&walk);
    starts[file->lines] = length;
    if (!verba_finis.ok(&(VerbaFinisCfg){.cap = EMBED_SIZEOF(s_text_bytes), .at = length}))
    {
        lng_refused("the lines of the file pass the bytes of its join");
    }
    // the blocks counted, then taken once at their count, then found again into the cell
    unsigned int blocks = 0u;
    embed_word from = 0u;
    KlangBlock found;
    while (klang_block_find(s_text_bytes, length, from, "krs", &found))
    {
        blocks += 1u;
        from = found.closed;
    }
    KlangBlock *const block = (KlangBlock *)lng_taken(platform_cell_taken(
        ((embed_word)blocks + 1u) * EMBED_SIZEOF(KlangBlock), platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    from = 0u;
    for (unsigned int at = 0u; (at < blocks) && klang_block_find(s_text_bytes, length, from, "krs", &block[at]);
         at += 1u)
    {
        from = block[at].closed;
    }
    // each part is at most its line, and each line ends in one terminator
    const embed_word capacity = length + 1u;
    if (inside != EMBED_NULL)
    {
        krs_lines_taken(inside, file->lines, capacity);
    }
    if (outside != EMBED_NULL)
    {
        krs_lines_taken(outside, file->lines, capacity);
    }
    embed_word in = 0u;
    embed_word out = 0u;
    for (unsigned int at = 0u; at < file->lines; at += 1u)
    {
        const embed_word start = starts[at];
        // the line ends before the newline that the join put after it
        const embed_word end = starts[at + 1u] - 1u;
        const embed_word in_start = in;
        const embed_word out_start = out;
        embed_word cursor = start;
        for (unsigned int one = 0u; one < blocks; one += 1u)
        {
            const embed_word low = (block[one].text > start) ? block[one].text : start;
            const embed_word high = (block[one].text_end < end) ? block[one].text_end : end;
            if ((inside != EMBED_NULL) && (low < high))
            {
                krs_part_put(inside, capacity, &in, &s_text_bytes[low], high - low);
            }
            if ((block[one].closed <= cursor) || (block[one].opened >= end))
            {
                continue;
            }
            if ((outside != EMBED_NULL) && (block[one].opened > cursor))
            {
                krs_part_put(outside, capacity, &out, &s_text_bytes[cursor], block[one].opened - cursor);
            }
            cursor = (block[one].closed < end) ? block[one].closed : end;
        }
        if ((outside != EMBED_NULL) && (cursor < end))
        {
            krs_part_put(outside, capacity, &out, &s_text_bytes[cursor], end - cursor);
        }
        if (inside != EMBED_NULL)
        {
            inside->text[in] = '\0';
            inside->line[at] = &inside->text[in_start];
            in += 1u;
        }
        if (outside != EMBED_NULL)
        {
            outside->text[out] = '\0';
            outside->line[at] = &outside->text[out_start];
            out += 1u;
        }
    }
    platform_cell_released(block, platform_place_g_program_owner);
    platform_cell_released(starts, platform_place_g_program_owner);
}

void krs_lines_read(KfileLines *file, KrsLines *lines)
{
    krs_block_parts(file, lines, EMBED_NULL);
}

// every match of "folds the <fold> put for <put>" in `line`, the two put after the words of `folds` and `puts`
static void krs_folds(const char *line, LngFew *folds, LngFew *puts)
{
    static const char s_folds[] = "folds the ";
    static const char s_put[] = " put for ";
    const char *at = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = line, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                .other = s_folds, .other_cap = PLATFORM_TEXT_TO_TERMINATOR, .ci = EMBED_FALSE);
    while (at != EMBED_NULL)
    {
        const char *const fold = at + (EMBED_SIZEOF(s_folds) - 1u);
        const embed_word fold_length = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = fold,
                                                  .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = s_space);
        const char *next = at + 1;
        if ((fold_length != 0u) &&
            (lng_text_order(&fold[fold_length], s_put, (embed_word)(EMBED_SIZEOF(s_put) - 1u)) == 0))
        {
            const char *const put = &fold[fold_length + (EMBED_SIZEOF(s_put) - 1u)];
            const embed_word put_length = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = put,
                                                     .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = s_space);
            if (put_length != 0u)
            {
                lng_few_add(folds, fold, fold_length);
                lng_few_add(puts, put, put_length);
                next = &put[put_length];
            }
        }
        at = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = next, .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = s_folds,
                        .other_cap = PLATFORM_TEXT_TO_TERMINATOR, .ci = EMBED_FALSE);
    }
}

// every use of a word of a ksc at `path`, the ksc's own lines `outside`, counted or put in `used`
static void ksc_walk(const char *path, const KrsLines *outside, KrsUses *used)
{
    for (unsigned int at = 0u; at < outside->count; at += 1u)
    {
        const char *const line = outside->line[at];
        Who who;
        int named_found = 0;
        if ((line[0] == '\0') || (line[0] == '#') || kfile_lines_who_line(line, &who, &named_found))
        {
            continue;
        }
        // the first four tokens of the line, the most that the walk reads; `tokens` counts those found
        const embed_word length =
            EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = line, .cap = PLATFORM_TEXT_TO_TERMINATOR);
        embed_word place = 0u;
        LngWord token[4];
        unsigned int tokens = 0u;
        while ((tokens < 4u) && krs_token_next(line, length, &place, &token[tokens]))
        {
            tokens += 1u;
        }
        if (tokens == 0u)
        {
            continue;
        }
        char where[KRS_WHERE_BYTES];
        krs_where(path, at + 1u, where, EMBED_SIZEOF(where));
        krs_use(used, token[0].text, where);
        static const char *const s_naming[4] = {"channel", "class", "count", "compile"};
        if (lng_one_of(token[0].text, s_naming, 4u) && (tokens > 1u))
        {
            krs_use(used, token[1].text, where);
        }
        if ((EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = token[0].text, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                        .other = "count", .ci = EMBED_FALSE)) &&
            (tokens > 2u))
        {
            krs_uses_put(used, token[2].text,
                         EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = token[2].text, .cap = EMBED_SIZEOF(LngWord)),
                         where);
        }
        if ((EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = token[0].text, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                        .other = "compile", .ci = EMBED_FALSE)) &&
            (tokens > 3u))
        {
            LngFew folds;
            LngFew puts;
            folds.count = 0u;
            puts.count = 0u;
            krs_folds(line, &folds, &puts);
            // the fourth word, its colons at its end cut
            char *const named = token[3].text;
            embed_word count = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = named, .cap = EMBED_SIZEOF(LngWord));
            while ((count != 0u) && (named[count - 1u] == ':'))
            {
                count -= 1u;
            }
            named[count] = '\0';
            for (unsigned int fold = 0u; fold < folds.count; fold += 1u)
            {
                krs_use(used, folds.word[fold].text, where);
                krs_use(used, puts.word[fold].text, where);
                krs_use(used, named, where);
            }
        }
    }
}

void ksc_words_read(const char *path, KfileLines *file, KrsUses *used)
{
    KrsLines outside = {EMBED_NULL, EMBED_NULL, 0u};
    krs_block_parts(file, EMBED_NULL, &outside);
    ksc_walk(path, &outside, used);
    krs_uses_taken(used);
    ksc_walk(path, &outside, used);
    krs_uses_settled(used);
    krs_lines_ended(&outside);
}

// The length of a literal or a name at `text`, or 0 where none starts there. It reads a name in braces, a C name, a
// hex number with its u, or a decimal number with its suffix
static embed_word krs_literal_at(const char *text)
{
    embed_word name = 0u;
    embed_word length = 0u;
    embed_word past = 0u;
    if (krs_braced_at(text, 0u, &name, &length, &past))
    {
        return past;
    }
    static const char s_name_start[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
    // Explicit cast reads the character as the byte that the search takes
    if ((text[0] != '\0') && (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = s_name_start,
                                         .cap = PLATFORM_TEXT_TO_TERMINATOR, .byte = (embed_u8)text[0]) != EMBED_NULL))
    {
        return 1u + EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = &text[1], .cap = PLATFORM_TEXT_TO_TERMINATOR,
                               .other = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789");
    }
    if ((text[0] == '0') && (text[1] == 'x'))
    {
        const embed_word digits = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = &text[2],
                                             .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = "0123456789abcdefABCDEF");
        if (digits != 0u)
        {
            return 2u + digits + ((text[2u + digits] == 'u') ? 1u : 0u);
        }
    }
    const embed_word digits = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text, .cap = PLATFORM_TEXT_TO_TERMINATOR,
                                         .other = "0123456789");
    if (digits == 0u)
    {
        return 0u;
    }
    static const char *const s_suffix[5] = {"ull", "ul", "u", "ll", "l"};
    for (unsigned int at = 0u; at < 5u; at += 1u)
    {
        const embed_word suffix =
            EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_suffix[at], .cap = PLATFORM_TEXT_TO_TERMINATOR);
        if (lng_text_order(&text[digits], s_suffix[at], (embed_word)(suffix)) == 0)
        {
            return digits + suffix;
        }
    }
    return digits;
}

// the operator the punctuator `punctuator` writes: a compound assignment its operator, every other punctuator itself
static void krs_punctuator_operator(const char *punctuator, LngWord *operator_word)
{
    const embed_word length =
        EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = punctuator, .cap = PLATFORM_TEXT_TO_TERMINATOR);
    static const char *const s_compared[4] = {"<=", ">=", "==", "!="};
    // a compound assignment of C ends in one `=`, and its operator is the rest
    const int compound = (length > 1u) && (punctuator[length - 1u] == '=') && !lng_one_of(punctuator, s_compared, 4u);
    lng_word_set(operator_word, punctuator, compound ? (length - 1u) : length);
}

void krs_c_operators(const char *text, LngFew *operators)
{
    operators->count = 0u;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = PLATFORM_TEXT_TO_TERMINATOR);
    // The text with each written newline a newline, then each note from `//` to the next backslash cut, then each
    // literal and name a space. Each of the three is a cell of the temporary tier that the call gives back
    char *const unescaped =
        (char *)lng_taken(platform_cell_taken(length + 1u, platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    embed_word size = 0u;
    for (embed_word at = 0u; at < length;)
    {
        const char *const slash =
            (const char *)EMBED_CALL(memor.chr, MemoriaCfg, .src = &text[at], .bytes = length - at, .val = '\\');
        // the backslash lies inside the text, at or above `at`
        const embed_word plain = (slash != EMBED_NULL) ? (embed_word)(slash - &text[at]) : (length - at);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &unescaped[size], .src = &text[at], .bytes = plain);
        size += plain;
        at += plain;
        if (at < length)
        {
            const int newline = (text[at + 1u] == 'n');
            unescaped[size] = newline ? '\n' : '\\';
            size += 1u;
            at += newline ? 2u : 1u;
        }
    }
    unescaped[size] = '\0';
    char *const unnoted =
        (char *)lng_taken(platform_cell_taken(size + 1u, platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    embed_word copied = 0u;
    for (embed_word at = 0u; at < size;)
    {
        const char *const note = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = &unescaped[at], .cap = size - at,
                                            .other = "//", .other_cap = PLATFORM_TEXT_TO_TERMINATOR, .ci = EMBED_FALSE);
        // the note lies inside the text, at or above `at`
        const embed_word plain = (note != EMBED_NULL) ? (embed_word)(note - &unescaped[at]) : (size - at);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &unnoted[copied], .src = &unescaped[at], .bytes = plain);
        copied += plain;
        at += plain;
        if (at < size)
        {
            at += 2u + EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = &unescaped[at + 2u],
                                  .cap = PLATFORM_TEXT_TO_TERMINATOR, .other = "\\");
        }
    }
    unnoted[copied] = '\0';
    char *const stripped =
        (char *)lng_taken(platform_cell_taken(copied + 1u, platform_place_g_program_owner, PLATFORM_TIER_TEMPORARY));
    embed_word left = 0u;
    for (embed_word at = 0u; at < copied;)
    {
        const embed_word literal = krs_literal_at(&unnoted[at]);
        stripped[left] = (literal != 0u) ? ' ' : unnoted[at];
        left += 1u;
        at += (literal != 0u) ? literal : 1u;
    }
    stripped[left] = '\0';

    // each punctuator the text writes, marked once at its place among C's punctuators
    unsigned char seen[KRS_PUNCTUATORS] = {0u};
    for (embed_word at = 0u; at < left;)
    {
        at += EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = &stripped[at], .cap = left - at, .other = s_space);
        if (at >= left)
        {
            break;
        }
        unsigned int which = 0u;
        while ((which < KRS_PUNCTUATORS) &&
               (lng_text_order(&stripped[at], s_punctuators[which],
                               (embed_word)(EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_punctuators[which],
                                                       .cap = PLATFORM_TEXT_TO_TERMINATOR))) != 0))
        {
            which += 1u;
        }
        if (which == KRS_PUNCTUATORS)
        {
            at += 1u;
            continue;
        }
        seen[which] = 1u;
        at += EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_punctuators[which], .cap = PLATFORM_TEXT_TO_TERMINATOR);
    }
    for (unsigned int which = 0u; which < KRS_PUNCTUATORS; which += 1u)
    {
        LngWord operator_word;
        krs_punctuator_operator(s_punctuators[which], &operator_word);
        if ((seen[which] != 0u) && lng_one_of(operator_word.text, s_krs_checked, KRS_CHECKED))
        {
            lng_few_add(
                operators, operator_word.text,
                EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = operator_word.text, .cap = EMBED_SIZEOF(LngWord)));
        }
    }
    lng_few_settled(operators);
    platform_cell_released(stripped, platform_place_g_program_owner);
    platform_cell_released(unnoted, platform_place_g_program_owner);
    platform_cell_released(unescaped, platform_place_g_program_owner);
}

// the operator C writes for `operator_text`
static const char *krs_family(const char *operator_text)
{
    for (unsigned int at = 0u; at < KRS_FAMILY; at += 1u)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_krs_family[at][0], .cap = PLATFORM_TEXT_TO_TERMINATOR,
                       .other = operator_text, .ci = EMBED_FALSE))
        {
            return s_krs_family[at][1];
        }
    }
    return operator_text;
}

void krs_form_findings(const LngTable *table, const LngWord *names, const char *const *texts, unsigned long long count,
                       LngNotes *findings)
{
    // The operators each word claims, every row of it taken together, C's operator for each: a pair of the word and
    // the operator. The call counts the pairs, then takes them once and fills them. A target's own word names no form
    // of the transpiler's
    unsigned long long claim_count = 0ULL;
    for (unsigned int row = 0u; row < table->rows; row += 1u)
    {
        if (!lng_row_targeted(table, row))
        {
            LngFew operators;
            lng_operators_of(table, row, &operators);
            claim_count += operators.count;
        }
    }
    LngPair *const claims = lng_pairs_taken(claim_count);
    LngWord *const doing = lng_words_taken(table->rows);
    unsigned long long filled = 0ULL;
    unsigned long long doing_count = 0ULL;
    for (unsigned int row = 0u; row < table->rows; row += 1u)
    {
        if (lng_row_targeted(table, row))
        {
            continue;
        }
        const char *const word = lng_cell_or_none(table, row, "word");
        LngFew operators;
        lng_operators_of(table, row, &operators);
        for (unsigned int at = 0u; at < operators.count; at += 1u)
        {
            lng_pair_set(&claims[filled], word, krs_family(operators.word[at].text));
            filled += 1ULL;
        }
        if (lng_same(lng_cell_or_none(table, row, "type"), "doing"))
        {
            lng_word_set(&doing[doing_count], word, lng_length(word));
            doing_count += 1ULL;
        }
    }
    claim_count = lng_pairs_settled(claims, filled);
    doing_count = lng_words_settled(doing, doing_count);
    for (unsigned long long form = 0ULL; form < count; form += 1ULL)
    {
        const char *const name = names[form].text;
        LngFew words;
        words.count = 0u;
        lng_words_of(name, &words);
        // the operators every word of the name claims, counted over the runs, then taken once, filled and settled
        unsigned long long claimed_count = 0ULL;
        for (unsigned int at = 0u; at < words.count; at += 1u)
        {
            unsigned long long first = 0ULL;
            claimed_count += lng_pairs_run(claims, claim_count, words.word[at].text, &first);
        }
        LngWord *const claimed = lng_words_taken(claimed_count);
        claimed_count = 0ULL;
        for (unsigned int at = 0u; at < words.count; at += 1u)
        {
            unsigned long long first = 0ULL;
            const unsigned long long its = lng_pairs_run(claims, claim_count, words.word[at].text, &first);
            for (unsigned long long one = 0ULL; one < its; one += 1ULL)
            {
                claimed[claimed_count] = claims[first + one].member;
                claimed_count += 1ULL;
            }
        }
        claimed_count = lng_words_settled(claimed, claimed_count);
        LngFew written;
        krs_c_operators(texts[form], &written);
        for (unsigned int at = 0u; at < words.count; at += 1u)
        {
            unsigned long long first = 0ULL;
            const unsigned long long its = lng_pairs_run(claims, claim_count, words.word[at].text, &first);
            // the run holds its members in the order of their bytes, each once, and so does `checked`
            LngFew checked;
            checked.count = 0u;
            for (unsigned long long one = 0ULL; one < its; one += 1ULL)
            {
                const char *const family = claims[first + one].member.text;
                if (lng_one_of(family, s_krs_checked, KRS_CHECKED))
                {
                    lng_few_add(&checked, family, lng_length(family));
                }
            }
            int writes = 0;
            for (unsigned int one = 0u; (one < checked.count) && !writes; one += 1u)
            {
                writes = lng_words_has(written.word, written.count, checked.word[one].text);
            }
            if (lng_words_has(doing, doing_count, words.word[at].text) && (checked.count != 0u) && !writes)
            {
                VerbaLinea *const note = lng_note_line(findings);
                mmgr_line_put(note, name);
                mmgr_line_put(note, " claims ");
                lng_words_put(note, checked.word, checked.count, " ");
                mmgr_line_put(note, " through ");
                mmgr_line_put(note, words.word[at].text);
                mmgr_line_put(note, ", and its form writes none of it");
                lng_note_ended(findings);
            }
        }
        LngFew unclaimed;
        unclaimed.count = 0u;
        for (unsigned int at = 0u; at < written.count; at += 1u)
        {
            if (!lng_words_has(claimed, claimed_count, written.word[at].text))
            {
                unclaimed.word[unclaimed.count] = written.word[at];
                unclaimed.count += 1u;
            }
        }
        if (unclaimed.count != 0u)
        {
            VerbaLinea *const note = lng_note_line(findings);
            mmgr_line_put(note, name);
            mmgr_line_put(note, " writes ");
            lng_words_put(note, unclaimed.word, unclaimed.count, " ");
            mmgr_line_put(note, ", which no word of its name claims");
            lng_note_ended(findings);
        }
        platform_cell_released(claimed, platform_place_g_program_owner);
    }
    platform_cell_released(doing, platform_place_g_program_owner);
    platform_cell_released(claims, platform_place_g_program_owner);
}

void krs_used_check(const LngTable *table, const char *path, const KrsUses *used, LngNotes *defects)
{
    char target[256];
    lng_target_of(path, target, EMBED_SIZEOF(target));
    for (unsigned long long at = 0ULL; at < used->count; at += 1ULL)
    {
        unsigned int count = 0u;
        const unsigned int *const rows = lng_rows_of(table, "word", used->use[at].word.text, &count);
        int contained = 0;
        for (unsigned int one = 0u; (one < count) && !contained; one += 1u)
        {
            const char *const row_target = lng_cell_or_none(table, rows[one], "target");
            contained = (row_target[0] == '\0') || lng_same(row_target, target);
        }
        if (!contained)
        {
            VerbaLinea *const note = lng_note_line(defects);
            mmgr_line_put(note, used->use[at].word.text);
            mmgr_line_put(note, " is used at ");
            mmgr_line_put(note, used->use[at].where);
            mmgr_line_put(note, " and no table contains it");
            lng_note_ended(defects);
        }
    }
}
