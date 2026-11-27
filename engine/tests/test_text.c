#include "internal.h"
#include "test.h"

static void check_normalized(const char *input, const char *expected)
{
    char *output = NULL;
    CHECK(pada_text_normalize(input, &output) == PADA_OK);
    CHECK(strcmp(output, expected) == 0);
    free(output);
}

static void check_folded(const char *input, const char *expected)
{
    UChar32 *points = NULL;
    size_t length = 0;
    CHECK(pada_fold(input, &points, &length) == PADA_OK);
    UChar32 *wanted = NULL;
    size_t wanted_length = 0;
    CHECK(pada_fold(expected, &wanted, &wanted_length) == PADA_OK);
    CHECK(length == wanted_length);
    CHECK(memcmp(points, wanted, length * sizeof *points) == 0);
    free(points);
    free(wanted);
}

int main(void)
{
    check_normalized(NULL, "");
    check_normalized("  word \t\n", "word");
    check_normalized("\xc2\xa0word\xe3\x80\x80", "word");
    check_normalized("e\xcc\x81", "\xc3\xa9");
    check_normalized("\xf0\x90\x8d\x88", "\xf0\x90\x8d\x88");

    char *output = NULL;
    CHECK(pada_text_normalize("\xff", &output) == PADA_ERROR_UTF8);
    CHECK(pada_text_normalize("\xc3", &output) == PADA_ERROR_UTF8);
    CHECK(pada_text_normalize("\xed\xa0\x80", &output) == PADA_ERROR_UTF8);
    CHECK(pada_text_normalize("\xc0\xaf", &output) == PADA_ERROR_UTF8);
    CHECK(output == NULL);

    check_folded("Éléphant", "elephant");
    check_folded("İstanbul", "istanbul");
    check_folded("ısı", "isi");
    check_folded("ŋ ø ł đ æ ɛ ɔ ə ɣ ʃ", "ng o l d ae e o e g sh");
    check_folded("STRASSE", "straße");
    check_folded("Ёлка", "елка");
    check_folded("ʼa ’a", "'a 'a");
    check_folded("  two \t  words ", "two words");
    check_folded("t\xcd\xa1s", "ts");
    check_folded("pa\xe2\x80\x8c" "da", "pada");

    UChar32 *with_sign = NULL;
    size_t with_sign_length = 0;
    CHECK(pada_fold("कु", &with_sign, &with_sign_length) == PADA_OK);
    CHECK(with_sign_length == 2);
    free(with_sign);
    return 0;
}
