#include <stdlib.h>
#include <unicode/uchar.h>
#include <unicode/unorm2.h>
#include <unicode/ustring.h>
#include <unicode/utf16.h>

#include "internal.h"

typedef struct {
    UChar32 from;
    const char *to;
} replacement;

static const replacement replacements[] = {
    {0x00E6, "ae"}, {0x00F0, "d"},  {0x00F8, "o"},  {0x00FE, "th"},
    {0x0111, "d"},  {0x0127, "h"},  {0x0131, "i"},  {0x0142, "l"},
    {0x014B, "ng"}, {0x0153, "oe"}, {0x0167, "t"},  {0x0192, "f"},
    {0x0199, "k"},  {0x01B4, "y"},  {0x01DD, "e"},  {0x0251, "a"},
    {0x0253, "b"},  {0x0254, "o"},  {0x0257, "d"},  {0x0259, "e"},
    {0x025B, "e"},  {0x0261, "g"},  {0x0263, "g"},  {0x0268, "i"},
    {0x0272, "ny"}, {0x0283, "sh"}, {0x028B, "v"},  {0x0292, "zh"},
    {0x0060, "'"},  {0x00B4, "'"},  {0x02B9, "'"},  {0x02BB, "'"},
    {0x02BC, "'"},  {0x2018, "'"},  {0x2019, "'"},
};

static bool in_range(UChar32 point, UChar32 first, UChar32 last)
{
    return point >= first && point <= last;
}

static bool is_optional_mark(UChar32 point)
{
    if (u_charType(point) != U_NON_SPACING_MARK && u_charType(point) != U_ENCLOSING_MARK) {
        return false;
    }
    return in_range(point, 0x0300, 0x036F) || in_range(point, 0x0483, 0x0489)
        || in_range(point, 0x0591, 0x05C7) || in_range(point, 0x0610, 0x061A)
        || in_range(point, 0x064B, 0x065F) || point == 0x0670
        || in_range(point, 0x06D6, 0x06ED) || in_range(point, 0x1AB0, 0x1AFF)
        || in_range(point, 0x1DC0, 0x1DFF) || in_range(point, 0x20D0, 0x20FF)
        || in_range(point, 0xFE20, 0xFE2F);
}

static const char *replacement_for(UChar32 point)
{
    for (size_t i = 0; i < sizeof replacements / sizeof replacements[0]; i++) {
        if (replacements[i].from == point) {
            return replacements[i].to;
        }
    }
    return NULL;
}

static pada_status fold_case(const UChar *text, int32_t length, UChar **out, int32_t *out_length)
{
    UErrorCode error = U_ZERO_ERROR;
    int32_t needed = u_strFoldCase(NULL, 0, text, length, U_FOLD_CASE_DEFAULT, &error);
    if (error != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(error)) {
        return PADA_ERROR_MEMORY;
    }
    UChar *buffer = malloc(((size_t)needed + 1) * sizeof *buffer);
    if (buffer == NULL) {
        return PADA_ERROR_MEMORY;
    }
    error = U_ZERO_ERROR;
    u_strFoldCase(buffer, needed + 1, text, length, U_FOLD_CASE_DEFAULT, &error);
    if (U_FAILURE(error)) {
        free(buffer);
        return PADA_ERROR_MEMORY;
    }
    *out = buffer;
    *out_length = needed;
    return PADA_OK;
}

static pada_status decompose(const UChar *text, int32_t length, UChar **out, int32_t *out_length)
{
    UErrorCode error = U_ZERO_ERROR;
    const UNormalizer2 *normalizer = unorm2_getNFDInstance(&error);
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

static pada_status simplify(const UChar *text, int32_t length, UChar32 **out, size_t *out_length)
{
    UChar32 *points = malloc(((size_t)length * 2 + 1) * sizeof *points);
    if (points == NULL) {
        return PADA_ERROR_MEMORY;
    }
    size_t count = 0;
    bool pending_space = false;
    int32_t position = 0;
    while (position < length) {
        UChar32 point;
        U16_NEXT(text, position, length, point);
        if (is_optional_mark(point) || u_charType(point) == U_FORMAT_CHAR) {
            continue;
        }
        if (u_isUWhiteSpace(point)) {
            pending_space = count > 0;
            continue;
        }
        if (pending_space) {
            points[count++] = ' ';
            pending_space = false;
        }
        const char *plain = replacement_for(point);
        if (plain == NULL) {
            points[count++] = point;
            continue;
        }
        for (; *plain != '\0'; plain++) {
            points[count++] = (unsigned char)*plain;
        }
    }
    *out = points;
    *out_length = count;
    return PADA_OK;
}

pada_status pada_fold(const char *text, UChar32 **out, size_t *out_length)
{
    UChar *decoded = NULL;
    int32_t decoded_length = 0;
    pada_status status = pada_text_to_utf16(text, &decoded, &decoded_length);
    if (status != PADA_OK) {
        return status;
    }
    UChar *folded = NULL;
    int32_t folded_length = 0;
    status = fold_case(decoded, decoded_length, &folded, &folded_length);
    free(decoded);
    if (status != PADA_OK) {
        return status;
    }
    UChar *decomposed = NULL;
    int32_t decomposed_length = 0;
    status = decompose(folded, folded_length, &decomposed, &decomposed_length);
    free(folded);
    if (status != PADA_OK) {
        return status;
    }
    status = simplify(decomposed, decomposed_length, out, out_length);
    free(decomposed);
    return status;
}
