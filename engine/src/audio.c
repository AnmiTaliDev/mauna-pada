#include <miniaudio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

#define PADA_AUDIO_LIMIT (32 * 1024 * 1024)

struct pada_player {
    ma_engine engine;
    ma_decoder decoder;
    ma_sound sound;
    void *data;
    bool loaded;
};

static pada_status read_file(const char *path, void **out, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return PADA_ERROR_IO;
    }
    pada_status status = PADA_OK;
    long size = -1;
    if (fseek(file, 0, SEEK_END) == 0) {
        size = ftell(file);
    }
    if (size < 0 || fseek(file, 0, SEEK_SET) != 0) {
        status = PADA_ERROR_IO;
    } else if (size == 0 || size > PADA_AUDIO_LIMIT) {
        status = PADA_ERROR_AUDIO;
    }
    void *data = NULL;
    if (status == PADA_OK) {
        data = malloc((size_t)size);
        if (data == NULL) {
            status = PADA_ERROR_MEMORY;
        } else if (fread(data, 1, (size_t)size, file) != (size_t)size) {
            status = PADA_ERROR_IO;
        }
    }
    fclose(file);
    if (status != PADA_OK) {
        free(data);
        return status;
    }
    *out = data;
    *out_size = (size_t)size;
    return PADA_OK;
}

static pada_status check_decodable(const void *data, size_t size)
{
    ma_decoder decoder;
    if (ma_decoder_init_memory(data, size, NULL, &decoder) != MA_SUCCESS) {
        return PADA_ERROR_AUDIO;
    }
    unsigned char frame[MA_MAX_CHANNELS * sizeof(float)];
    ma_uint64 frames = 0;
    ma_decoder_read_pcm_frames(&decoder, frame, 1, &frames);
    ma_decoder_uninit(&decoder);
    return frames == 1 ? PADA_OK : PADA_ERROR_AUDIO;
}

static pada_status store(sqlite3 *database, const char *name, const void *data, size_t size, int64_t *out_id)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = pada_sql_prepare(database, "INSERT INTO audio(name, data) VALUES(?1, ?2)", &statement);
    if (status != PADA_OK) {
        return status;
    }
    sqlite3_bind_text(statement, 1, name, -1, SQLITE_STATIC);
    sqlite3_bind_blob64(statement, 2, data, size, SQLITE_STATIC);
    int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    if (step != SQLITE_DONE) {
        return PADA_ERROR_DATABASE;
    }
    *out_id = sqlite3_last_insert_rowid(database);
    return PADA_OK;
}

pada_status pada_audio_import(pada_dictionary *dictionary, const char *path, int64_t *out_id)
{
    if (dictionary == NULL || path == NULL || out_id == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    const char *slash = strrchr(path, '/');
    char *name = NULL;
    pada_status status = pada_text_normalize(slash == NULL ? path : slash + 1, &name);
    if (status != PADA_OK) {
        return status;
    }
    void *data = NULL;
    size_t size = 0;
    status = read_file(path, &data, &size);
    if (status == PADA_OK) {
        status = check_decodable(data, size);
    }
    if (status == PADA_OK) {
        status = store(dictionary->database, name, data, size, out_id);
    }
    free(data);
    free(name);
    return status;
}

static pada_status load_audio(sqlite3 *database, int64_t id, void **out, size_t *out_size)
{
    sqlite3_stmt *statement = NULL;
    pada_status status = pada_sql_prepare(database, "SELECT data FROM audio WHERE id = ?1", &statement);
    if (status != PADA_OK) {
        return status;
    }
    sqlite3_bind_int64(statement, 1, id);
    int step = sqlite3_step(statement);
    if (step != SQLITE_ROW) {
        status = step == SQLITE_DONE ? PADA_ERROR_NOT_FOUND : PADA_ERROR_DATABASE;
    } else {
        const void *blob = sqlite3_column_blob(statement, 0);
        size_t size = (size_t)sqlite3_column_bytes(statement, 0);
        void *copy = size == 0 ? NULL : malloc(size);
        if (copy == NULL) {
            status = size == 0 ? PADA_ERROR_AUDIO : PADA_ERROR_MEMORY;
        } else {
            memcpy(copy, blob, size);
            *out = copy;
            *out_size = size;
        }
    }
    sqlite3_finalize(statement);
    return status;
}

void pada_audio_stop(pada_dictionary *dictionary)
{
    if (dictionary == NULL || dictionary->player == NULL || !dictionary->player->loaded) {
        return;
    }
    pada_player *player = dictionary->player;
    ma_sound_uninit(&player->sound);
    ma_decoder_uninit(&player->decoder);
    free(player->data);
    player->data = NULL;
    player->loaded = false;
}

void pada_player_discard(pada_dictionary *dictionary)
{
    if (dictionary->player == NULL) {
        return;
    }
    pada_audio_stop(dictionary);
    ma_engine_uninit(&dictionary->player->engine);
    free(dictionary->player);
    dictionary->player = NULL;
}

static pada_status ensure_player(pada_dictionary *dictionary)
{
    if (dictionary->player != NULL) {
        return PADA_OK;
    }
    pada_player *player = calloc(1, sizeof *player);
    if (player == NULL) {
        return PADA_ERROR_MEMORY;
    }
    if (ma_engine_init(NULL, &player->engine) != MA_SUCCESS) {
        free(player);
        return PADA_ERROR_AUDIO;
    }
    dictionary->player = player;
    return PADA_OK;
}

static pada_status start(pada_player *player, void *data, size_t size)
{
    if (ma_decoder_init_memory(data, size, NULL, &player->decoder) != MA_SUCCESS) {
        return PADA_ERROR_AUDIO;
    }
    if (ma_sound_init_from_data_source(&player->engine, &player->decoder, 0, NULL, &player->sound)
        != MA_SUCCESS) {
        ma_decoder_uninit(&player->decoder);
        return PADA_ERROR_AUDIO;
    }
    player->data = data;
    player->loaded = true;
    return ma_sound_start(&player->sound) == MA_SUCCESS ? PADA_OK : PADA_ERROR_AUDIO;
}

pada_status pada_audio_play(pada_dictionary *dictionary, int64_t id)
{
    if (dictionary == NULL) {
        return PADA_ERROR_ARGUMENT;
    }
    void *data = NULL;
    size_t size = 0;
    pada_status status = load_audio(dictionary->database, id, &data, &size);
    if (status != PADA_OK) {
        return status;
    }
    status = ensure_player(dictionary);
    if (status == PADA_OK) {
        pada_audio_stop(dictionary);
        status = start(dictionary->player, data, size);
    }
    if (status != PADA_OK && (dictionary->player == NULL || !dictionary->player->loaded)) {
        free(data);
    }
    return status;
}
