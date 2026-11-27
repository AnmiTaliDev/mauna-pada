#include <stdlib.h>

#include "internal.h"

static size_t smaller(size_t left, size_t right)
{
    return left < right ? left : right;
}

size_t pada_distance(const UChar32 *left, size_t left_length, const UChar32 *right, size_t right_length, size_t limit)
{
    size_t gap = left_length > right_length ? left_length - right_length : right_length - left_length;
    if (gap > limit) {
        return limit + 1;
    }
    size_t width = right_length + 1;
    size_t *rows = malloc(3 * width * sizeof *rows);
    if (rows == NULL) {
        return limit + 1;
    }
    size_t *before = rows;
    size_t *previous = rows + width;
    size_t *current = rows + 2 * width;
    for (size_t j = 0; j < width; j++) {
        previous[j] = j;
    }
    for (size_t i = 1; i <= left_length; i++) {
        current[0] = i;
        size_t best = i;
        for (size_t j = 1; j < width; j++) {
            size_t cost = left[i - 1] == right[j - 1] ? 0 : 1;
            size_t value = smaller(smaller(previous[j] + 1, current[j - 1] + 1), previous[j - 1] + cost);
            if (i > 1 && j > 1 && left[i - 1] == right[j - 2] && left[i - 2] == right[j - 1]) {
                value = smaller(value, before[j - 2] + 1);
            }
            current[j] = value;
            best = smaller(best, value);
        }
        if (best > limit) {
            free(rows);
            return limit + 1;
        }
        size_t *spare = before;
        before = previous;
        previous = current;
        current = spare;
    }
    size_t result = previous[right_length];
    free(rows);
    return result > limit ? limit + 1 : result;
}
