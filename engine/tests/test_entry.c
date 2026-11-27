#include "test.h"

int main(void)
{
    char path[128];
    temporary_path(path, sizeof path, "entry");
    pada_dictionary *dictionary = NULL;
    CHECK(pada_open(path, 1, &dictionary) == PADA_OK);

    pada_variant variants[] = {
        {PADA_VARIANT_SPELLING, " colour ", NULL, "British", 0, NULL},
        {PADA_VARIANT_PRONUNCIATION, NULL, "ˈkʌlɚ", "US", 0, NULL},
    };
    char *glosses[] = {"hue", "   ", "paint"};
    pada_entry draft = {0, "  color ", "ˈkʌlə", "noun", "countable", 0, NULL, variants, 2, glosses, 3};
    int64_t id = 0;
    CHECK(pada_entry_save(dictionary, &draft, &id) == PADA_OK);
    CHECK(id != 0);

    pada_entry *loaded = NULL;
    CHECK(pada_entry_load(dictionary, id, &loaded) == PADA_OK);
    CHECK(strcmp(loaded->lemma, "color") == 0);
    CHECK(strcmp(loaded->ipa, "ˈkʌlə") == 0);
    CHECK(strcmp(loaded->part_of_speech, "noun") == 0);
    CHECK(strcmp(loaded->grammar, "countable") == 0);
    CHECK(loaded->variant_count == 2);
    CHECK(strcmp(loaded->variants[0].text, "colour") == 0);
    CHECK(strcmp(loaded->variants[0].label, "British") == 0);
    CHECK(loaded->variants[1].kind == PADA_VARIANT_PRONUNCIATION);
    CHECK(strcmp(loaded->variants[1].ipa, "ˈkʌlɚ") == 0);
    CHECK(loaded->gloss_count == 2);
    CHECK(strcmp(loaded->glosses[1], "paint") == 0);
    pada_entry_free(loaded);

    draft.id = id;
    draft.lemma = "tint";
    draft.variant_count = 0;
    draft.gloss_count = 1;
    int64_t same = 0;
    CHECK(pada_entry_save(dictionary, &draft, &same) == PADA_OK);
    CHECK(same == id);
    CHECK(pada_entry_load(dictionary, id, &loaded) == PADA_OK);
    CHECK(strcmp(loaded->lemma, "tint") == 0);
    CHECK(loaded->variant_count == 0);
    CHECK(loaded->gloss_count == 1);
    pada_entry_free(loaded);

    draft.lemma = "   ";
    CHECK(pada_entry_save(dictionary, &draft, &same) == PADA_ERROR_ARGUMENT);
    draft.lemma = "\xff";
    CHECK(pada_entry_save(dictionary, &draft, &same) == PADA_ERROR_UTF8);
    draft.lemma = "tint";
    pada_variant empty = {PADA_VARIANT_SPELLING, "", "a", "", 0, NULL};
    draft.variants = &empty;
    draft.variant_count = 1;
    CHECK(pada_entry_save(dictionary, &draft, &same) == PADA_ERROR_ARGUMENT);
    draft.variant_count = 0;

    draft.lemma = "changed";
    draft.audio_id = 999;
    CHECK(pada_entry_save(dictionary, &draft, &same) == PADA_ERROR_DATABASE);
    CHECK(pada_entry_load(dictionary, id, &loaded) == PADA_OK);
    CHECK(strcmp(loaded->lemma, "tint") == 0);
    pada_entry_free(loaded);
    draft.audio_id = 0;

    draft.id = 999;
    CHECK(pada_entry_save(dictionary, &draft, &same) == PADA_ERROR_NOT_FOUND);

    CHECK(pada_entry_delete(dictionary, id) == PADA_OK);
    CHECK(pada_entry_load(dictionary, id, &loaded) == PADA_ERROR_NOT_FOUND);
    CHECK(pada_entry_delete(dictionary, id) == PADA_ERROR_NOT_FOUND);

    pada_close(dictionary);
    unlink(path);
    return 0;
}
