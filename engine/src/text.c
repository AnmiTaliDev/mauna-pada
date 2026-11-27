#include <stdlib.h>
#include <unicode/uchar.h>
#include <unicode/unorm2.h>
#include <unicode/ustring.h>
#include <unicode/utf16.h>

#include "internal.h"

pada_status pada_text_to_utf16(const char *text, UChar **out, int32_t *out_length)
{
    UErrorCode error = U_ZERO_ERROR;
    int32_t length = 0;
    u_strFromUTF8(NULL, 0, &length, text, -1, &error);
    if (error != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(error)) {
        return PADA_ERROR_UTF8;
    }
    UChar *buffer = malloc(((size_t)length + 1) * sizeof *buffer);
    if (buffer == NULL) {
        return PADA_ERROR_MEMORY;
    }
    error = U_ZERO_ERROR;
    u_strFromUTF8(buffer, length + 1, NULL, text, -1, &error);
    if (U_FAILURE(error)) {
        free(buffer);
        return PADA_ERROR_UTF8;
    }
    *out = buffer;
    *out_length = length;
    return PADA_OK;
}

static pada_status compose(const UChar *text, int32_t length, UChar **out, int32_t *out_length)
{
    UErrorCode error = U_ZERO_ERROR;
    const UNormalizer2 *normalizer = unorm2_getNFCInstance(&error);
    if (U_FAILURE(error)) {
        return PADA_ERROR_MEMORY;
    }
    int32_t needed = unorm2_normalize(normalizer, text, length, NULL, 0, &error);
    if (error != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(error)) {
        return PADA_ERROR_MEMORY;
    }
    UChar *buffer = malloc(((size_t)needed + 1) * sizeof *buffer);
    if (buffer == NULL) {
        return PADA_ERROR_MEMORY;
    }
    error = U_ZERO_ERROR;
    unorm2_normalize(normalizer, text, length, buffer, needed + 1, &error);
    if (U_FAILURE(error)) {
        free(buffer);
        return PADA_ERROR_MEMORY;
    }
    *out = buffer;
    *out_length = needed;
    return PADA_OK;
}

static pada_status encode_trimmed(const UChar *text, int32_t length, char **out)
{
    int32_t start = 0;
    int32_t end = length;
    while (start < end) {
        int32_t next = start;
        UChar32 point;
        U16_NEXT(text, next, end, point);
        if (!u_isUWhiteSpace(point)) {
            break;
        }
        start = next;
    }
    while (end > start && u_isUWhiteSpace(text[end - 1])) {
        end--;
    }
    size_t capacity = (size_t)(end - start) * 3 + 1;
    char *buffer = malloc(capacity);
    if (buffer == NULL) {
        return PADA_ERROR_MEMORY;
    }
    UErrorCode error = U_ZERO_ERROR;
    u_strToUTF8(buffer, (int32_t)capacity, NULL, text + start, end - start, &error);
    if (U_FAILURE(error)) {
        free(buffer);
        return PADA_ERROR_UTF8;
    }
    *out = buffer;
    return PADA_OK;
}

pada_status pada_text_normalize(const char *text, char **out)
{
    UChar *decoded = NULL;
    int32_t decoded_length = 0;
    pada_status status = pada_text_to_utf16(text == NULL ? "" : text, &decoded, &decoded_length);
    if (status != PADA_OK) {
        return status;
    }
    UChar *composed = NULL;
    int32_t composed_length = 0;
    status = compose(decoded, decoded_length, &composed, &composed_length);
    free(decoded);
    if (status != PADA_OK) {
        return status;
    }
    status = encode_trimmed(composed, composed_length, out);
    free(composed);
    return status;
}
