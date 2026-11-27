#include <sqlite3.h>

#include "test.h"

static void write_wave(const char *path)
{
    static const unsigned char header[] = {
        'R', 'I', 'F', 'F', 52, 0, 0, 0, 'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0, 0x40, 0x1f, 0, 0, 0x80, 0x3e, 0, 0, 2, 0, 16, 0,
        'd', 'a', 't', 'a', 16, 0, 0, 0,
    };
    static const unsigned char samples[16] = {0};
    FILE *file = fopen(path, "wb");
    CHECK(file != NULL);
    CHECK(fwrite(header, 1, sizeof header, file) == sizeof header);
    CHECK(fwrite(samples, 1, sizeof samples, file) == sizeof samples);
    fclose(file);
}

static int count_audio(const char *path)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *statement = NULL;
    CHECK(sqlite3_open(path, &database) == SQLITE_OK);
    CHECK(sqlite3_prepare_v2(database, "SELECT count(*) FROM audio", -1, &statement, NULL) == SQLITE_OK);
    CHECK(sqlite3_step(statement) == SQLITE_ROW);
    int count = sqlite3_column_int(statement, 0);
    sqlite3_finalize(statement);
    sqlite3_close(database);
    return count;
}

int main(void)
{
    char path[128];
    char wave[128];
    temporary_path(path, sizeof path, "audio");
    temporary_path(wave, sizeof wave, "звук.wav");
    write_wave(wave);
    pada_dictionary *dictionary = NULL;
    CHECK(pada_open(path, 1, &dictionary) == PADA_OK);

    int64_t kept = 0;
    int64_t unused = 0;
    CHECK(pada_audio_import(dictionary, wave, &kept) == PADA_OK);
    CHECK(pada_audio_import(dictionary, wave, &unused) == PADA_OK);
    CHECK(pada_audio_import(dictionary, "missing.wav", &unused) == PADA_ERROR_IO);
    CHECK(pada_audio_play(dictionary, 999) == PADA_ERROR_NOT_FOUND);

    pada_entry entry = {0};
    entry.lemma = "word";
    entry.audio_id = kept;
    int64_t id = 0;
    CHECK(pada_entry_save(dictionary, &entry, &id) == PADA_OK);
    pada_entry *loaded = NULL;
    CHECK(pada_entry_load(dictionary, id, &loaded) == PADA_OK);
    CHECK(loaded->audio_id == kept);
    CHECK(strcmp(loaded->audio_name, wave) == 0);
    pada_entry_free(loaded);

    pada_close(dictionary);
    CHECK(count_audio(path) == 1);

    FILE *file = fopen(wave, "wb");
    CHECK(file != NULL);
    fputs("not audio", file);
    fclose(file);
    CHECK(pada_open(path, 0, &dictionary) == PADA_OK);
    CHECK(pada_audio_import(dictionary, wave, &unused) == PADA_ERROR_AUDIO);
    pada_close(dictionary);

    unlink(path);
    unlink(wave);
    return 0;
}
