#include "internal.h"
#include "test.h"

static size_t distance(const char *left, const char *right, size_t limit)
{
    UChar32 *first = NULL;
    UChar32 *second = NULL;
    size_t first_length = 0;
    size_t second_length = 0;
    CHECK(pada_fold(left, &first, &first_length) == PADA_OK);
    CHECK(pada_fold(right, &second, &second_length) == PADA_OK);
    size_t result = pada_distance(first, first_length, second, second_length, limit);
    free(first);
    free(second);
    return result;
}

int main(void)
{
    CHECK(distance("word", "word", 2) == 0);
    CHECK(distance("word", "ward", 2) == 1);
    CHECK(distance("word", "wrod", 2) == 1);
    CHECK(distance("word", "wor", 2) == 1);
    CHECK(distance("word", "swords", 2) == 2);
    CHECK(distance("", "ab", 2) == 2);
    CHECK(distance("ab", "", 2) == 2);
    CHECK(distance("kitten", "sitting", 3) == 3);
    CHECK(distance("kitten", "sitting", 2) == 3);
    CHECK(distance("a", "abcdef", 2) == 3);
    CHECK(distance("слово", "своло", 2) == 2);
    return 0;
}
