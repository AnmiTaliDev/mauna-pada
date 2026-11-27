#include <stdlib.h>
#include <string.h>
#include <unicode/ucol.h>

#include "internal.h"

typedef struct {
    char *text;
    UChar32 *folded;
    size_t folded_length;
} search_key;

typedef struct {
    int64_t id;
    char *lemma;
    UChar *sort_text;
    int32_t sort_length;
    search_key *keys;
    size_t key_count;
} record;

struct pada_index {
    record *records;
    size_t count;
};

typedef struct {
    char *exact;
    UChar32 *folded;
    size_t length;
    size_t fuzzy_limit;
} search_query;

typedef struct {
    const record *record;
    const char *matched;
    int32_t match;
    int32_t distance;
    size_t order;
} candidate;

static void index_free(pada_index *index)
{
    if (index == NULL) {
        return;
    }
    for (size_t i = 0; i < index->count; i++) {
        record *item = &index->records[i];
        for (size_t k = 0; k < item->key_count; k++) {
            free(item->keys[k].text);
            free(item->keys[k].folded);
        }
        free(item->keys);
        free(item->lemma);
        free(item->sort_text);
    }
    free(index->records);
    free(index);
}

void pada_index_discard(pada_dictionary *dictionary)
{
    index_free(dictionary->index);
    dictionary->index = NULL;
}

static pada_status add_key(record *item, sqlite3_stmt *statement, int column)
{
    search_key *grown = realloc(item->keys, (item->key_count + 1) * sizeof *grown);
    if (grown == NULL) {
        return PADA_ERROR_MEMORY;
    }
    item->keys = grown;
    search_key *key = &grown[item->key_count++];
    memset(key, 0, sizeof *key);
    pada_status status = pada_sql_column_text(statement, column, &key->text);
    if (status == PADA_OK) {
        status = pada_fold(key->text, &key->folded, &key->folded_length);
    }
    return status;
}

static pada_status add_record(pada_index *index, size_t *capacity, sqlite3_stmt *statement)
{
    if (index->count == *capacity) {
        size_t wanted = *capacity == 0 ? 64 : *capacity * 2;
        record *grown = realloc(index->records, wanted * sizeof *grown);
        if (grown == NULL) {
            return PADA_ERROR_MEMORY;
        }
        index->records = grown;
        *capacity = wanted;
    }
    record *item = &index->records[index->count++];
    memset(item, 0, sizeof *item);
    item->id = sqlite3_column_int64(statement, 0);
    pada_status status = pada_sql_column_text(statement, 1, &item->lemma);
    if (status == PADA_OK) {
        status = pada_text_to_utf16(item->lemma, &item->sort_text, &item->sort_length);
    }
    if (status == PADA_OK) {
        status = add_key(item, statement, 1);
    }
    return status;
}

static pada_status load_records(sqlite3 *database, pada_index *index)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = pada_sql_prepare(database, "SELECT id, lemma FROM entry ORDER BY id", &statement);
    if (status != PADA_OK) {
        return status;
    }
    size_t capacity = 0;
    int step = SQLITE_DONE;
    while (status == PADA_OK && (step = sqlite3_step(statement)) == SQLITE_ROW) {
        status = add_record(index, &capacity, statement);
    }
    sqlite3_finalize(statement);
    if (status == PADA_OK && step != SQLITE_DONE) {
        status = PADA_ERROR_DATABASE;
    }
    return status;
}

static pada_status load_variant_keys(sqlite3 *database, pada_index *index)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = pada_sql_prepare(database,
        "SELECT entry_id, text FROM variant WHERE text <> '' ORDER BY entry_id, position", &statement);
    if (status != PADA_OK) {
        return status;
    }
    size_t at = 0;
    int step = SQLITE_DONE;
    while (status == PADA_OK && (step = sqlite3_step(statement)) == SQLITE_ROW) {
        int64_t id = sqlite3_column_int64(statement, 0);
        while (at < index->count && index->records[at].id < id) {
            at++;
        }
        if (at < index->count && index->records[at].id == id) {
            status = add_key(&index->records[at], statement, 1);
        }
    }
    sqlite3_finalize(statement);
    if (status == PADA_OK && step != SQLITE_DONE) {
        status = PADA_ERROR_DATABASE;
    }
    return status;
}

static int compare_records(const UCollator *collator, const record *left, const record *right)
{
    UCollationResult result = ucol_strcoll(collator, left->sort_text, left->sort_length,
        right->sort_text, right->sort_length);
    if (result != UCOL_EQUAL) {
        return result == UCOL_LESS ? -1 : 1;
    }
    return (left->id > right->id) - (left->id < right->id);
}

static void merge(const UCollator *collator, record *records, record *spare, size_t count)
{
    if (count < 2) {
        return;
    }
    size_t middle = count / 2;
    merge(collator, records, spare, middle);
    merge(collator, records + middle, spare, count - middle);
    size_t left = 0;
    size_t right = middle;
    for (size_t i = 0; i < count; i++) {
        bool take_left = right == count
            || (left < middle && compare_records(collator, &records[left], &records[right]) <= 0);
        spare[i] = take_left ? records[left++] : records[right++];
    }
    memcpy(records, spare, count * sizeof *records);
}

static pada_status sort_records(pada_index *index)
{
    if (index->count < 2) {
        return PADA_OK;
    }
    UErrorCode error = U_ZERO_ERROR;
    UCollator *collator = ucol_open("", &error);
    if (U_FAILURE(error)) {
        return PADA_ERROR_MEMORY;
    }
    record *spare = malloc(index->count * sizeof *spare);
    if (spare != NULL) {
        merge(collator, index->records, spare, index->count);
    }
    ucol_close(collator);
    free(spare);
    return spare == NULL ? PADA_ERROR_MEMORY : PADA_OK;
}

static pada_status ensure_index(pada_dictionary *dictionary)
{
    if (dictionary->index != NULL) {
        return PADA_OK;
    }
    pada_index *index = calloc(1, sizeof *index);
    if (index == NULL) {
        return PADA_ERROR_MEMORY;
    }
    pada_status status = load_records(dictionary->database, index);
    if (status == PADA_OK) {
        status = load_variant_keys(dictionary->database, index);
    }
    if (status == PADA_OK) {
        status = sort_records(index);
    }
    if (status != PADA_OK) {
        index_free(index);
        return status;
    }
    dictionary->index = index;
    return PADA_OK;
}

static bool contains_at(const search_key *key, const search_query *query, size_t offset)
{
    return memcmp(key->folded + offset, query->folded, query->length * sizeof *query->folded) == 0;
}

static bool match_key(const search_key *key, const search_query *query, int32_t *match, int32_t *distance)
{
    *distance = 0;
    if (strcmp(key->text, query->exact) == 0) {
        *match = PADA_MATCH_EXACT;
        return true;
    }
    if (query->length == 0) {
        return false;
    }
    if (key->folded_length >= query->length) {
        if (contains_at(key, query, 0)) {
            *match = key->folded_length == query->length ? PADA_MATCH_NORMALIZED : PADA_MATCH_PREFIX;
            return true;
        }
        for (size_t offset = 1; offset + query->length <= key->folded_length; offset++) {
            if (contains_at(key, query, offset)) {
                *match = PADA_MATCH_SUBSTRING;
                return true;
            }
        }
    }
    if (query->fuzzy_limit == 0) {
        return false;
    }
    size_t found = pada_distance(query->folded, query->length, key->folded, key->folded_length,
        query->fuzzy_limit);
    if (found > query->fuzzy_limit) {
        return false;
    }
    *match = PADA_MATCH_FUZZY;
    *distance = (int32_t)found;
    return true;
}

static bool match_record(const record *item, const search_query *query, candidate *best)
{
    bool found = false;
    for (size_t k = 0; k < item->key_count; k++) {
        int32_t match = 0;
        int32_t distance = 0;
        if (!match_key(&item->keys[k], query, &match, &distance)) {
            continue;
        }
        if (!found || match < best->match || (match == best->match && distance < best->distance)) {
            best->record = item;
            best->matched = item->keys[k].text;
            best->match = match;
            best->distance = distance;
            found = true;
        }
    }
    return found;
}

static int compare_candidates(const void *left_pointer, const void *right_pointer)
{
    const candidate *left = left_pointer;
    const candidate *right = right_pointer;
    if (left->match != right->match) {
        return left->match - right->match;
    }
    if (left->distance != right->distance) {
        return left->distance - right->distance;
    }
    return (left->order > right->order) - (left->order < right->order);
}

static size_t collect(const pada_index *index, const search_query *query, candidate *candidates)
{
    bool everything = query->exact[0] == '\0';
    size_t found = 0;
    for (size_t i = 0; i < index->count; i++) {
        const record *item = &index->records[i];
        candidate *slot = &candidates[found];
        if (everything) {
            *slot = (candidate){item, item->lemma, PADA_MATCH_ALL, 0, i};
            found++;
        } else if (match_record(item, query, slot)) {
            slot->order = i;
            found++;
        }
    }
    qsort(candidates, found, sizeof *candidates, compare_candidates);
    return found;
}

static pada_status build_query(const char *text, search_query *query)
{
    pada_status status = pada_text_normalize(text, &query->exact);
    if (status == PADA_OK) {
        status = pada_fold(query->exact, &query->folded, &query->length);
    }
    if (status == PADA_OK) {
        query->fuzzy_limit = query->length < 3 ? 0 : query->length <= 5 ? 1 : 2;
    }
    return status;
}

void pada_results_free(pada_results *results)
{
    if (results == NULL) {
        return;
    }
    for (size_t i = 0; i < results->count; i++) {
        free(results->hits[i].lemma);
        free(results->hits[i].matched);
    }
    free(results->hits);
    free(results);
}

static pada_status copy_hits(const candidate *candidates, size_t count, pada_results *results)
{
    if (count == 0) {
        return PADA_OK;
    }
    results->hits = calloc(count, sizeof *results->hits);
    if (results->hits == NULL) {
        return PADA_ERROR_MEMORY;
    }
    for (size_t i = 0; i < count; i++) {
        pada_hit *hit = &results->hits[i];
        results->count++;
        hit->entry_id = candidates[i].record->id;
        hit->match = candidates[i].match;
        hit->distance = candidates[i].distance;
        hit->lemma = strdup(candidates[i].record->lemma);
        hit->matched = strdup(candidates[i].matched);
        if (hit->lemma == NULL || hit->matched == NULL) {
            return PADA_ERROR_MEMORY;
        }
    }
    return PADA_OK;
}

pada_status pada_search(pada_dictionary *dictionary, const char *query, size_t limit, pada_results **out)
{
    if (dictionary == NULL || out == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    *out = NULL;
    pada_status status = ensure_index(dictionary);
    if (status != PADA_OK) {
        return status;
    }
    search_query prepared = {0};
    status = build_query(query, &prepared);
    candidate *candidates = NULL;
    pada_results *results = NULL;
    if (status == PADA_OK) {
        candidates = malloc((dictionary->index->count + 1) * sizeof *candidates);
        results = calloc(1, sizeof *results);
        if (candidates == NULL || results == NULL) {
            status = PADA_ERROR_MEMORY;
        }
    }
    if (status == PADA_OK) {
        results->total = collect(dictionary->index, &prepared, candidates);
        status = copy_hits(candidates, results->total < limit ? results->total : limit, results);
    }
    free(candidates);
    free(prepared.exact);
    free(prepared.folded);
    if (status != PADA_OK) {
        pada_results_free(results);
        return status;
    }
    *out = results;
    return PADA_OK;
}
