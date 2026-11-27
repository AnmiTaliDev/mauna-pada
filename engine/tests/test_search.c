#include "test.h"

static int64_t add(pada_dictionary *dictionary, char *lemma, char *spelling)
{
    pada_variant variant = {PADA_VARIANT_SPELLING, spelling, NULL, NULL, 0, NULL};
    pada_entry entry = {0};
    entry.lemma = lemma;
    entry.variants = &variant;
    entry.variant_count = spelling == NULL ? 0 : 1;
    int64_t id = 0;
    CHECK(pada_entry_save(dictionary, &entry, &id) == PADA_OK);
    return id;
}

static pada_results *search(pada_dictionary *dictionary, const char *query, size_t limit)
{
    pada_results *results = NULL;
    CHECK(pada_search(dictionary, query, limit, &results) == PADA_OK);
    return results;
}

int main(void)
{
    char path[128];
    temporary_path(path, sizeof path, "search");
    pada_dictionary *dictionary = NULL;
    CHECK(pada_open(path, 1, &dictionary) == PADA_OK);

    pada_results *results = search(dictionary, "", 10);
    CHECK(results->total == 0 && results->count == 0);
    pada_results_free(results);

    add(dictionary, "zebra", NULL);
    add(dictionary, "éclair", NULL);
    add(dictionary, "resume", NULL);
    int64_t accented = add(dictionary, "résumé", NULL);
    add(dictionary, "resumed", NULL);
    add(dictionary, "presume", NULL);
    int64_t color = add(dictionary, "color", "colour");
    add(dictionary, "apple", NULL);

    results = search(dictionary, "  ", 3);
    CHECK(results->total == 8 && results->count == 3);
    CHECK(strcmp(results->hits[0].lemma, "apple") == 0);
    CHECK(strcmp(results->hits[1].lemma, "color") == 0);
    CHECK(strcmp(results->hits[2].lemma, "éclair") == 0);
    CHECK(results->hits[0].match == PADA_MATCH_ALL);
    pada_results_free(results);

    results = search(dictionary, "re\xcc\x81sume\xcc\x81", 10);
    CHECK(results->count == 4);
    CHECK(results->hits[0].entry_id == accented);
    CHECK(results->hits[0].match == PADA_MATCH_EXACT);
    CHECK(strcmp(results->hits[1].lemma, "resume") == 0);
    CHECK(results->hits[1].match == PADA_MATCH_NORMALIZED);
    CHECK(strcmp(results->hits[2].lemma, "resumed") == 0);
    CHECK(results->hits[2].match == PADA_MATCH_PREFIX);
    CHECK(strcmp(results->hits[3].lemma, "presume") == 0);
    CHECK(results->hits[3].match == PADA_MATCH_SUBSTRING);
    pada_results_free(results);

    results = search(dictionary, "COLOUR", 10);
    CHECK(results->count >= 1);
    CHECK(results->hits[0].entry_id == color);
    CHECK(strcmp(results->hits[0].matched, "colour") == 0);
    CHECK(results->hits[0].match == PADA_MATCH_NORMALIZED);
    pada_results_free(results);

    results = search(dictionary, "zbera", 10);
    CHECK(results->count == 1);
    CHECK(results->hits[0].match == PADA_MATCH_FUZZY);
    CHECK(results->hits[0].distance == 1);
    pada_results_free(results);

    results = search(dictionary, "zz", 10);
    CHECK(results->count == 0);
    pada_results_free(results);

    results = search(dictionary, "\xcc\x81", 10);
    CHECK(results->count == 0);
    pada_results_free(results);

    CHECK(pada_search(dictionary, "\xff", 10, &results) == PADA_ERROR_UTF8);

    CHECK(pada_entry_delete(dictionary, color) == PADA_OK);
    results = search(dictionary, "colour", 10);
    CHECK(results->count == 0);
    pada_results_free(results);

    pada_close(dictionary);
    unlink(path);
    return 0;
}
