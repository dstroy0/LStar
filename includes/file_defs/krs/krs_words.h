// LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
// krs_words.h: the words of the rulesets and of the other k-files, against the table of the transpiler's words
// (deps/verto/src/lng/lng.h). The check reads every file as the run stores it, each line without its end
// (kfile_lines.h). It reads the text of a block of the ruleset's language, `__krs__(` to `)__krs__` (klang.h), in that
// language.
//
// A word of a k-file that no table contains is a defect. A `doing` word whose form writes none of the operators it
// claims is a finding. So is an operator the form writes that no word of its name claims
#ifndef KRS_WORDS_H
#define KRS_WORDS_H
#include "deps/verto/src/lng/lng.h"
#include "embed_types.h"
#include "file_defs/kfile_lines/kfile_lines.h"
#ifdef __cplusplus
extern "C"
{
#endif
// the bytes of the place of a use, its terminator among them: a path, a colon and a line's number
#define KRS_WHERE_BYTES 256u
    // a word of a file and the place of its first use
    typedef struct
    {
        LngWord word;
        char where[KRS_WHERE_BYTES];
    } KrsUse;
    // The words of a file, each with the place of its first use, in the order of the words. One cell of the temporary
    // tier holds `room` uses. Where `use` is EMBED_NULL, each put counts. krs_uses_ended gives the cell back
    typedef struct
    {
        KrsUse *use;
        unsigned long long count;
        unsigned long long room;
    } KrsUses;
    // The texts of the lines of a file, one for each line, terminated. One cell of the temporary tier holds the texts
    // and one holds `line`, each taken at its count. krs_lines_ended gives the two back
    typedef struct
    {
        char *text;
        const char **line;
        unsigned int count;
    } KrsLines;
    // the use of `length` bytes at `word` at `where` counted, or put where `used` holds its cell
    void krs_uses_put(KrsUses *used, const char *word, embed_word length, const char *where);
    // the cell of `used` taken at the count that its puts counted, and the count empty for the puts that fill it
    void krs_uses_taken(KrsUses *used);
    // the uses of `used` in the order of their words, the first use of each word kept and the rest dropped
    void krs_uses_settled(KrsUses *used);
    // the cell of `used` given back, and `used` empty
    void krs_uses_ended(KrsUses *used);
    // the two cells of `lines` given back, and `lines` empty
    void krs_lines_ended(KrsLines *lines);
    // The form names the schema `text` lists, into `names` where it is not EMBED_NULL. The answer is their count
    unsigned long long krs_schema_forms(const char *text, LngWord *names);
    // Every word of a ruleset at `path`, from `lines` of its lines at `line`, into `used` with the place of its first
    // use. `used` starts empty. The words are the record a line opens with, the name it gives and its parameter names.
    // The forms a construct body calls are words too
    void krs_words_read(const char *path, const char *const *line, unsigned int lines, KrsUses *used);
    // The lines of a .kdm or a .ksc that a ruleset reads, into `lines` with one text for each line of `file`. The text
    // of a line is the text of the blocks of the ruleset's language on it, and a block in a block counts. For every
    // other line the text is "", and each line keeps its number
    void krs_lines_read(KfileLines *file, KrsLines *lines);
    // Every word of a ksc at `path`, `file`, into `used` with the place of its first use. `used` starts empty. The
    // words are the record a line opens with and the channel and class names. The folds of a compile line and the
    // parameter of each fold are words too. A who line is not the ksc's. The lines of a block of the ruleset's
    // language, its opener and closer too, are not the ksc's
    void ksc_words_read(const char *path, KfileLines *file, KrsUses *used);
    // The checked operators a C text writes, its literals and names stripped, into `operators` in the order of their
    // bytes
    void krs_c_operators(const char *text, LngFew *operators);
    // Each form of cu.krs, `count` of them, against the operators the words of its name claim. Its name is at `names`
    // and its text at the same place of `texts`. A `doing` word is a finding where the form writes none of its checked
    // operators. A checked operator that the form writes and no word of its name claims is a finding too. Each finding
    // goes into `findings`. A row with a target claims no operator for a form
    void krs_form_findings(const LngTable *table, const LngWord *names, const char *const *texts,
                           unsigned long long count, LngNotes *findings);
    // Defects of the words of one file, put into `defects`. Each word of `used` for the file at `path` is a defect
    // where no row of `table` contains it for that file. A row with an empty `target` contains its word for every file.
    // A row with a target contains its word only for a file of that target
    void krs_used_check(const LngTable *table, const char *path, const KrsUses *used, LngNotes *defects);
#ifdef __cplusplus
}
#endif
#endif
