#ifndef PADA_INTERNAL_H
#define PADA_INTERNAL_H

#include <sqlite3.h>
#include <stdbool.h>
#include <unicode/utypes.h>

#include "pada.h"

typedef struct pada_index pada_index;
typedef struct pada_player pada_player;

struct pada_dictionary {
    sqlite3 *database;
    pada_index *index;
    pada_player *player;
};

pada_status pada_text_normalize(const char *text, char **out);
pada_status pada_text_to_utf16(const char *text, UChar **out, int32_t *out_length);

pada_status pada_fold(const char *text, UChar32 **out, size_t *out_length);

size_t pada_distance(const UChar32 *left, size_t left_length, const UChar32 *right, size_t right_length, size_t limit);

pada_status pada_sql_run(sqlite3 *database, const char *sql);
pada_status pada_sql_prepare(sqlite3 *database, const char *sql, sqlite3_stmt **out);
pada_status pada_sql_column_text(sqlite3_stmt *statement, int column, char **out);

void pada_index_discard(pada_dictionary *dictionary);
void pada_player_discard(pada_dictionary *dictionary);

#endif
