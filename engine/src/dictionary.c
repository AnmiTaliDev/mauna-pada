#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "internal.h"

#define PADA_APPLICATION_ID 1346454593
#define PADA_SCHEMA_VERSION 1

static const char schema[] =
    "BEGIN;"
    "CREATE TABLE audio("
    " id INTEGER PRIMARY KEY AUTOINCREMENT,"
    " name TEXT NOT NULL,"
    " data BLOB NOT NULL);"
    "CREATE TABLE entry("
    " id INTEGER PRIMARY KEY AUTOINCREMENT,"
    " lemma TEXT NOT NULL,"
    " ipa TEXT NOT NULL,"
    " part_of_speech TEXT NOT NULL,"
    " grammar TEXT NOT NULL,"
    " audio_id INTEGER REFERENCES audio(id));"
    "CREATE TABLE variant("
    " entry_id INTEGER NOT NULL REFERENCES entry(id) ON DELETE CASCADE,"
    " position INTEGER NOT NULL,"
    " kind INTEGER NOT NULL,"
    " text TEXT NOT NULL,"
    " ipa TEXT NOT NULL,"
    " label TEXT NOT NULL,"
    " audio_id INTEGER REFERENCES audio(id),"
    " PRIMARY KEY(entry_id, position));"
    "CREATE TABLE gloss("
    " entry_id INTEGER NOT NULL REFERENCES entry(id) ON DELETE CASCADE,"
    " position INTEGER NOT NULL,"
    " text TEXT NOT NULL,"
    " PRIMARY KEY(entry_id, position));"
    "PRAGMA application_id = 1346454593;"
    "PRAGMA user_version = 1;"
    "COMMIT;";

static const char remove_unused_audio[] =
    "DELETE FROM audio WHERE id NOT IN ("
    " SELECT audio_id FROM entry WHERE audio_id IS NOT NULL"
    " UNION SELECT audio_id FROM variant WHERE audio_id IS NOT NULL)";

pada_status pada_sql_run(sqlite3 *database, const char *sql)
{
    return sqlite3_exec(database, sql, NULL, NULL, NULL) == SQLITE_OK ? PADA_OK : PADA_ERROR_DATABASE;
}

pada_status pada_sql_prepare(sqlite3 *database, const char *sql, sqlite3_stmt **out)
{
    return sqlite3_prepare_v2(database, sql, -1, out, NULL) == SQLITE_OK ? PADA_OK : PADA_ERROR_DATABASE;
}

pada_status pada_sql_column_text(sqlite3_stmt *statement, int column, char **out)
{
    const unsigned char *text = sqlite3_column_text(statement, column);
    char *copy = strdup(text == NULL ? "" : (const char *)text);
    if (copy == NULL) {
        return PADA_ERROR_MEMORY;
    }
    *out = copy;
    return PADA_OK;
}

static pada_status read_number(sqlite3 *database, const char *sql, int64_t *out)
{
    sqlite3_stmt *statement = NULL;
    if (sqlite3_prepare_v2(database, sql, -1, &statement, NULL) != SQLITE_OK) {
        return sqlite3_errcode(database) == SQLITE_NOTADB ? PADA_ERROR_FORMAT : PADA_ERROR_DATABASE;
    }
    int step = sqlite3_step(statement);
    if (step == SQLITE_ROW) {
        *out = sqlite3_column_int64(statement, 0);
    }
    sqlite3_finalize(statement);
    if (step == SQLITE_ROW) {
        return PADA_OK;
    }
    return step == SQLITE_NOTADB ? PADA_ERROR_FORMAT : PADA_ERROR_DATABASE;
}

static pada_status check_schema(sqlite3 *database, bool create)
{
    int64_t application = 0;
    int64_t version = 0;
    int64_t objects = 0;
    pada_status status = read_number(database, "PRAGMA application_id", &application);
    if (status == PADA_OK) {
        status = read_number(database, "PRAGMA user_version", &version);
    }
    if (status == PADA_OK) {
        status = read_number(database, "SELECT count(*) FROM sqlite_master", &objects);
    }
    if (status != PADA_OK) {
        return status;
    }
    if (application == PADA_APPLICATION_ID) {
        return version == PADA_SCHEMA_VERSION ? PADA_OK : PADA_ERROR_FORMAT;
    }
    if (create && application == 0 && objects == 0) {
        return pada_sql_run(database, schema);
    }
    return PADA_ERROR_FORMAT;
}

pada_status pada_open(const char *path, int32_t create, pada_dictionary **out)
{
    if (path == NULL || *path == '\0' || out == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    *out = NULL;
    if (!create && access(path, F_OK) != 0) {
        return PADA_ERROR_IO;
    }
    pada_dictionary *dictionary = calloc(1, sizeof *dictionary);
    if (dictionary == NULL) {
        return PADA_ERROR_MEMORY;
    }
    int flags = SQLITE_OPEN_READWRITE | (create ? SQLITE_OPEN_CREATE : 0);
    pada_status status = PADA_OK;
    if (sqlite3_open_v2(path, &dictionary->database, flags, NULL) != SQLITE_OK) {
        status = PADA_ERROR_IO;
    }
    if (status == PADA_OK) {
        status = check_schema(dictionary->database, create != 0);
    }
    if (status == PADA_OK) {
        status = pada_sql_run(dictionary->database, "PRAGMA foreign_keys = ON");
    }
    if (status != PADA_OK) {
        sqlite3_close(dictionary->database);
        free(dictionary);
        return status;
    }
    *out = dictionary;
    return PADA_OK;
}

void pada_close(pada_dictionary *dictionary)
{
    if (dictionary == NULL) {
        return;
    }
    pada_player_discard(dictionary);
    pada_index_discard(dictionary);
    pada_sql_run(dictionary->database, remove_unused_audio);
    sqlite3_close(dictionary->database);
    free(dictionary);
}
