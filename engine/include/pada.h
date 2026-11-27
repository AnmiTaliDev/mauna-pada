#ifndef PADA_H
#define PADA_H

#include <stddef.h>
#include <stdint.h>

#define PADA_API __attribute__((visibility("default")))

typedef struct pada_dictionary pada_dictionary;

typedef enum {
    PADA_OK = 0,
    PADA_ERROR_ARGUMENT,
    PADA_ERROR_UTF8,
    PADA_ERROR_MEMORY,
    PADA_ERROR_IO,
    PADA_ERROR_DATABASE,
    PADA_ERROR_FORMAT,
    PADA_ERROR_NOT_FOUND,
    PADA_ERROR_AUDIO
} pada_status;

typedef enum {
    PADA_VARIANT_SPELLING = 0,
    PADA_VARIANT_PRONUNCIATION = 1
} pada_variant_kind;

typedef enum {
    PADA_MATCH_ALL = 0,
    PADA_MATCH_EXACT,
    PADA_MATCH_NORMALIZED,
    PADA_MATCH_PREFIX,
    PADA_MATCH_SUBSTRING,
    PADA_MATCH_FUZZY
} pada_match;

typedef struct {
    int32_t kind;
    char *text;
    char *ipa;
    char *label;
    int64_t audio_id;
    char *audio_name;
} pada_variant;

typedef struct {
    int64_t id;
    char *lemma;
    char *ipa;
    char *part_of_speech;
    char *grammar;
    int64_t audio_id;
    char *audio_name;
    pada_variant *variants;
    size_t variant_count;
    char **glosses;
    size_t gloss_count;
} pada_entry;

typedef struct {
    int64_t entry_id;
    char *lemma;
    char *matched;
    int32_t match;
    int32_t distance;
} pada_hit;

typedef struct {
    pada_hit *hits;
    size_t count;
    size_t total;
} pada_results;

PADA_API const char *pada_status_text(pada_status status);

PADA_API pada_status pada_open(const char *path, int32_t create, pada_dictionary **out);
PADA_API void pada_close(pada_dictionary *dictionary);

PADA_API pada_status pada_entry_load(pada_dictionary *dictionary, int64_t id, pada_entry **out);
PADA_API pada_status pada_entry_save(pada_dictionary *dictionary, const pada_entry *entry, int64_t *out_id);
PADA_API pada_status pada_entry_delete(pada_dictionary *dictionary, int64_t id);
PADA_API void pada_entry_free(pada_entry *entry);

PADA_API pada_status pada_search(pada_dictionary *dictionary, const char *query, size_t limit, pada_results **out);
PADA_API void pada_results_free(pada_results *results);

PADA_API pada_status pada_audio_import(pada_dictionary *dictionary, const char *path, int64_t *out_id);
PADA_API pada_status pada_audio_play(pada_dictionary *dictionary, int64_t id);
PADA_API void pada_audio_stop(pada_dictionary *dictionary);

#endif
