#include <sqlite3.h>

#include "test.h"

int main(void)
{
    char path[128];
    temporary_path(path, sizeof path, "словарь");
    pada_dictionary *dictionary = NULL;
    CHECK(pada_open(path, 0, &dictionary) == PADA_ERROR_IO);
    CHECK(access(path, F_OK) != 0);
    CHECK(pada_open(path, 1, &dictionary) == PADA_OK);
    pada_close(dictionary);
    CHECK(pada_open(path, 0, &dictionary) == PADA_OK);
    pada_close(dictionary);
    CHECK(pada_open(path, 1, &dictionary) == PADA_OK);
    pada_close(dictionary);
    unlink(path);

    FILE *file = fopen(path, "wb");
    CHECK(file != NULL);
    for (int i = 0; i < 100; i++) {
        fputs("this is not a database ", file);
    }
    fclose(file);
    CHECK(pada_open(path, 0, &dictionary) == PADA_ERROR_FORMAT);
    CHECK(pada_open(path, 1, &dictionary) == PADA_ERROR_FORMAT);
    CHECK(dictionary == NULL);
    unlink(path);

    sqlite3 *foreign = NULL;
    CHECK(sqlite3_open(path, &foreign) == SQLITE_OK);
    CHECK(sqlite3_exec(foreign, "CREATE TABLE other(value)", NULL, NULL, NULL) == SQLITE_OK);
    sqlite3_close(foreign);
    CHECK(pada_open(path, 1, &dictionary) == PADA_ERROR_FORMAT);
    unlink(path);

    CHECK(pada_open(NULL, 1, &dictionary) == PADA_ERROR_ARGUMENT);
    return 0;
}
