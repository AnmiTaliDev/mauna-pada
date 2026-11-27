#include <stdlib.h>
#include <string.h>

#include "internal.h"

static void variant_clear(pada_variant *variant)
{
    free(variant->text);
    free(variant->ipa);
    free(variant->label);
    free(variant->audio_name);
}

void pada_entry_free(pada_entry *entry)
{
    if (entry == NULL) {
        return;
    }
    free(entry->lemma);
    free(entry->ipa);
    free(entry->part_of_speech);
    free(entry->grammar);
    free(entry->audio_name);
    for (size_t i = 0; i < entry->variant_count; i++) {
        variant_clear(&entry->variants[i]);
    }
    free(entry->variants);
    for (size_t i = 0; i < entry->gloss_count; i++) {
        free(entry->glosses[i]);
    }
    free(entry->glosses);
    free(entry);
}

static pada_status prepare_for_entry(sqlite3 *database, const char *sql, int64_t id, sqlite3_stmt **out)
{
    pada_status status = pada_sql_prepare(database, sql, out);
    if (status == PADA_OK) {
        sqlite3_bind_int64(*out, 1, id);
    }
    return status;
}

static pada_status finish_rows(sqlite3_stmt *statement, int step, pada_status status)
{
    sqlite3_finalize(statement);
    if (status != PADA_OK) {
        return status;
    }
    return step == SQLITE_DONE ? PADA_OK : PADA_ERROR_DATABASE;
}

static pada_status load_head(sqlite3 *database, int64_t id, pada_entry *entry)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = prepare_for_entry(database,
        "SELECT e.lemma, e.ipa, e.part_of_speech, e.grammar, e.audio_id, a.name"
        " FROM entry e LEFT JOIN audio a ON a.id = e.audio_id WHERE e.id = ?1",
        id, &statement);
    if (status != PADA_OK) {
        return status;
    }
    int step = sqlite3_step(statement);
    if (step != SQLITE_ROW) {
        sqlite3_finalize(statement);
        return step == SQLITE_DONE ? PADA_ERROR_NOT_FOUND : PADA_ERROR_DATABASE;
    }
    char **fields[] = {&entry->lemma, &entry->ipa, &entry->part_of_speech, &entry->grammar};
    for (int column = 0; status == PADA_OK && column < 4; column++) {
        status = pada_sql_column_text(statement, column, fields[column]);
    }
    entry->id = id;
    entry->audio_id = sqlite3_column_int64(statement, 4);
    if (status == PADA_OK) {
        status = pada_sql_column_text(statement, 5, &entry->audio_name);
    }
    sqlite3_finalize(statement);
    return status;
}

static pada_status load_variant(sqlite3_stmt *statement, pada_entry *entry)
{
    pada_variant *grown = realloc(entry->variants, (entry->variant_count + 1) * sizeof *grown);
    if (grown == NULL) {
        return PADA_ERROR_MEMORY;
    }
    entry->variants = grown;
    pada_variant *variant = &grown[entry->variant_count++];
    memset(variant, 0, sizeof *variant);
    variant->kind = sqlite3_column_int(statement, 0);
    char **fields[] = {&variant->text, &variant->ipa, &variant->label};
    pada_status status = PADA_OK;
    for (int i = 0; status == PADA_OK && i < 3; i++) {
        status = pada_sql_column_text(statement, i + 1, fields[i]);
    }
    variant->audio_id = sqlite3_column_int64(statement, 4);
    if (status == PADA_OK) {
        status = pada_sql_column_text(statement, 5, &variant->audio_name);
    }
    return status;
}

static pada_status load_variants(sqlite3 *database, pada_entry *entry)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = prepare_for_entry(database,
        "SELECT v.kind, v.text, v.ipa, v.label, v.audio_id, a.name"
        " FROM variant v LEFT JOIN audio a ON a.id = v.audio_id"
        " WHERE v.entry_id = ?1 ORDER BY v.position",
        entry->id, &statement);
    if (status != PADA_OK) {
        return status;
    }
    int step = SQLITE_DONE;
    while (status == PADA_OK && (step = sqlite3_step(statement)) == SQLITE_ROW) {
        status = load_variant(statement, entry);
    }
    return finish_rows(statement, step, status);
}

static pada_status load_gloss(sqlite3_stmt *statement, pada_entry *entry)
{
    char **grown = realloc(entry->glosses, (entry->gloss_count + 1) * sizeof *grown);
    if (grown == NULL) {
        return PADA_ERROR_MEMORY;
    }
    entry->glosses = grown;
    pada_status status = pada_sql_column_text(statement, 0, &grown[entry->gloss_count]);
    if (status == PADA_OK) {
        entry->gloss_count++;
    }
    return status;
}

static pada_status load_glosses(sqlite3 *database, pada_entry *entry)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = prepare_for_entry(database,
        "SELECT text FROM gloss WHERE entry_id = ?1 ORDER BY position", entry->id, &statement);
    if (status != PADA_OK) {
        return status;
    }
    int step = SQLITE_DONE;
    while (status == PADA_OK && (step = sqlite3_step(statement)) == SQLITE_ROW) {
        status = load_gloss(statement, entry);
    }
    return finish_rows(statement, step, status);
}

pada_status pada_entry_load(pada_dictionary *dictionary, int64_t id, pada_entry **out)
{
    if (dictionary == NULL || out == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    *out = NULL;
    pada_entry *entry = calloc(1, sizeof *entry);
    if (entry == NULL) {
        return PADA_ERROR_MEMORY;
    }
    pada_status status = load_head(dictionary->database, id, entry);
    if (status == PADA_OK) {
        status = load_variants(dictionary->database, entry);
    }
    if (status == PADA_OK) {
        status = load_glosses(dictionary->database, entry);
    }
    if (status != PADA_OK) {
        pada_entry_free(entry);
        return status;
    }
    *out = entry;
    return PADA_OK;
}

static pada_status normalize_fields(const char *const *input, char ***output, size_t count)
{
    pada_status status = PADA_OK;
    for (size_t i = 0; status == PADA_OK && i < count; i++) {
        status = pada_text_normalize(input[i], output[i]);
    }
    return status;
}

static pada_status clean_variant(const pada_variant *source, pada_variant *target)
{
    if (source->kind != PADA_VARIANT_SPELLING && source->kind != PADA_VARIANT_PRONUNCIATION) {
        return PADA_ERROR_ARGUMENT;
    }
    target->kind = source->kind;
    target->audio_id = source->audio_id;
    const char *input[] = {source->text, source->ipa, source->label};
    char **output[] = {&target->text, &target->ipa, &target->label};
    pada_status status = normalize_fields(input, output, 3);
    if (status != PADA_OK) {
        return status;
    }
    bool has_text = target->text[0] != '\0';
    bool has_ipa = target->ipa[0] != '\0';
    if (target->kind == PADA_VARIANT_SPELLING) {
        return has_text ? PADA_OK : PADA_ERROR_ARGUMENT;
    }
    return has_text || has_ipa ? PADA_OK : PADA_ERROR_ARGUMENT;
}

static pada_status clean_variants(const pada_entry *source, pada_entry *target)
{
    if (source->variant_count == 0) {
        return PADA_OK;
    }
    if (source->variants == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    target->variants = calloc(source->variant_count, sizeof *target->variants);
    if (target->variants == NULL) {
        return PADA_ERROR_MEMORY;
    }
    pada_status status = PADA_OK;
    for (size_t i = 0; status == PADA_OK && i < source->variant_count; i++) {
        target->variant_count++;
        status = clean_variant(&source->variants[i], &target->variants[i]);
    }
    return status;
}

static pada_status clean_glosses(const pada_entry *source, pada_entry *target)
{
    if (source->gloss_count == 0) {
        return PADA_OK;
    }
    if (source->glosses == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    target->glosses = calloc(source->gloss_count, sizeof *target->glosses);
    if (target->glosses == NULL) {
        return PADA_ERROR_MEMORY;
    }
    for (size_t i = 0; i < source->gloss_count; i++) {
        char *gloss = NULL;
        pada_status status = pada_text_normalize(source->glosses[i], &gloss);
        if (status != PADA_OK) {
            return status;
        }
        if (gloss[0] == '\0') {
            free(gloss);
            continue;
        }
        target->glosses[target->gloss_count++] = gloss;
    }
    return PADA_OK;
}

static pada_status clean_entry(const pada_entry *source, pada_entry *target)
{
    target->id = source->id;
    target->audio_id = source->audio_id;
    const char *input[] = {source->lemma, source->ipa, source->part_of_speech, source->grammar};
    char **output[] = {&target->lemma, &target->ipa, &target->part_of_speech, &target->grammar};
    pada_status status = normalize_fields(input, output, 4);
    if (status == PADA_OK && target->lemma[0] == '\0') {
        status = PADA_ERROR_ARGUMENT;
    }
    if (status == PADA_OK) {
        status = clean_variants(source, target);
    }
    if (status == PADA_OK) {
        status = clean_glosses(source, target);
    }
    return status;
}

static void bind_text(sqlite3_stmt *statement, int index, const char *text)
{
    sqlite3_bind_text(statement, index, text, -1, SQLITE_STATIC);
}

static void bind_audio(sqlite3_stmt *statement, int index, int64_t audio_id)
{
    if (audio_id == 0) {
        sqlite3_bind_null(statement, index);
    } else {
        sqlite3_bind_int64(statement, index, audio_id);
    }
}

static pada_status step_done(sqlite3_stmt *statement)
{
    int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE ? PADA_OK : PADA_ERROR_DATABASE;
}

static pada_status write_head(sqlite3 *database, pada_entry *entry)
{
    const char *sql = entry->id == 0
        ? "INSERT INTO entry(lemma, ipa, part_of_speech, grammar, audio_id) VALUES(?1, ?2, ?3, ?4, ?5)"
        : "UPDATE entry SET lemma = ?1, ipa = ?2, part_of_speech = ?3, grammar = ?4, audio_id = ?5"
          " WHERE id = ?6";
    sqlite3_stmt *statement = NULL;
    pada_status status = pada_sql_prepare(database, sql, &statement);
    if (status != PADA_OK) {
        return status;
    }
    bind_text(statement, 1, entry->lemma);
    bind_text(statement, 2, entry->ipa);
    bind_text(statement, 3, entry->part_of_speech);
    bind_text(statement, 4, entry->grammar);
    bind_audio(statement, 5, entry->audio_id);
    if (entry->id != 0) {
        sqlite3_bind_int64(statement, 6, entry->id);
    }
    status = step_done(statement);
    if (status != PADA_OK) {
        return status;
    }
    if (entry->id == 0) {
        entry->id = sqlite3_last_insert_rowid(database);
        return PADA_OK;
    }
    return sqlite3_changes(database) == 1 ? PADA_OK : PADA_ERROR_NOT_FOUND;
}

static pada_status delete_rows(sqlite3 *database, const char *sql, int64_t id)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = prepare_for_entry(database, sql, id, &statement);
    return status == PADA_OK ? step_done(statement) : status;
}

static pada_status write_variant(sqlite3 *database, int64_t id, size_t position, const pada_variant *variant)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = prepare_for_entry(database,
        "INSERT INTO variant(entry_id, position, kind, text, ipa, label, audio_id)"
        " VALUES(?1, ?2, ?3, ?4, ?5, ?6, ?7)",
        id, &statement);
    if (status != PADA_OK) {
        return status;
    }
    sqlite3_bind_int64(statement, 2, (int64_t)position);
    sqlite3_bind_int(statement, 3, variant->kind);
    bind_text(statement, 4, variant->text);
    bind_text(statement, 5, variant->ipa);
    bind_text(statement, 6, variant->label);
    bind_audio(statement, 7, variant->audio_id);
    return step_done(statement);
}

static pada_status write_gloss(sqlite3 *database, int64_t id, size_t position, const char *gloss)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = prepare_for_entry(database,
        "INSERT INTO gloss(entry_id, position, text) VALUES(?1, ?2, ?3)", id, &statement);
    if (status != PADA_OK) {
        return status;
    }
    sqlite3_bind_int64(statement, 2, (int64_t)position);
    bind_text(statement, 3, gloss);
    return step_done(statement);
}

static pada_status write_entry(sqlite3 *database, pada_entry *entry)
{
    pada_status status = write_head(database, entry);
    if (status == PADA_OK) {
        status = delete_rows(database, "DELETE FROM variant WHERE entry_id = ?1", entry->id);
    }
    if (status == PADA_OK) {
        status = delete_rows(database, "DELETE FROM gloss WHERE entry_id = ?1", entry->id);
    }
    for (size_t i = 0; status == PADA_OK && i < entry->variant_count; i++) {
        status = write_variant(database, entry->id, i, &entry->variants[i]);
    }
    for (size_t i = 0; status == PADA_OK && i < entry->gloss_count; i++) {
        status = write_gloss(database, entry->id, i, entry->glosses[i]);
    }
    return status;
}

pada_status pada_entry_save(pada_dictionary *dictionary, const pada_entry *entry, int64_t *out_id)
{
    if (dictionary == NULL || entry == NULL || out_id == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    pada_entry *clean = calloc(1, sizeof *clean);
    if (clean == NULL) {
        return PADA_ERROR_MEMORY;
    }
    pada_status status = clean_entry(entry, clean);
    if (status == PADA_OK) {
        status = pada_sql_run(dictionary->database, "BEGIN IMMEDIATE");
        if (status == PADA_OK) {
            status = write_entry(dictionary->database, clean);
            if (status == PADA_OK) {
                status = pada_sql_run(dictionary->database, "COMMIT");
            }
            if (status != PADA_OK) {
                pada_sql_run(dictionary->database, "ROLLBACK");
            }
        }
    }
    if (status == PADA_OK) {
        *out_id = clean->id;
        pada_index_discard(dictionary);
    }
    pada_entry_free(clean);
    return status;
}

pada_status pada_entry_delete(pada_dictionary *dictionary, int64_t id)
{
    if (dictionary == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    pada_status status = delete_rows(dictionary->database, "DELETE FROM entry WHERE id = ?1", id);
    if (status != PADA_OK) {
        return status;
    }
    if (sqlite3_changes(dictionary->database) != 1) {
        return PADA_ERROR_NOT_FOUND;
    }
    pada_index_discard(dictionary);
    return PADA_OK;
}
