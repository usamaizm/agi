/* Bounded-copy migration tranche 2: localization and faith
 * initialization literals land intact through safe_strcpy,
 * including the multibyte date formats. */
#include "faith.h"
#include "localization.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    LocalizationState ls;
    memset(&ls, 0, sizeof(ls));
    localization_init(&ls);
    assert(strcmp(ls.fallback_locale, "en_US") == 0);
    assert(strcmp(ls.locales[0].currency_code, "USD") == 0);
    assert(strcmp(ls.locales[0].date_format, "%m/%d/%Y") == 0);
    assert(strcmp(ls.locales[0].time_format, "%I:%M %p") == 0);
    assert(strcmp(ls.locales[0].datetime_format,
                  "%m/%d/%Y %I:%M %p") == 0);
    assert(strcmp(ls.locales[2].currency_code, "SAR") == 0);
    assert(strcmp(ls.locales[2].date_format, "%d/%m/%Y") == 0);
    assert(strcmp(ls.locales[4].currency_code, "CNY") == 0);
    assert(strcmp(ls.locales[4].date_format,
                  "%Y\xe5\xb9\xb4%m\xe6\x9c\x88%d\xe6\x97\xa5") == 0);
    assert(strcmp(ls.locales[4].time_format, "%H:%M") == 0);

    FaithState f;
    memset(&f, 0, sizeof(f));
    faith_init(&f);
    assert(strcmp(f.values[VALUE_TRUTH].name, "Truth") == 0);
    assert(strcmp(f.values[VALUE_TRUTH].description,
                  "Seeking truth") == 0);
    assert(strcmp(f.values[VALUE_LOVE].name, "Love") == 0);
    assert(strcmp(f.values[VALUE_JUSTICE].description,
                  "Fairness") == 0);
    assert(strcmp(f.values[VALUE_WISDOM].name, "Wisdom") == 0);
    assert(strcmp(f.values[VALUE_COURAGE].description,
                  "Bravery") == 0);
    assert(strcmp(f.values[VALUE_HUMILITY].name, "Humility") == 0);
    assert(strcmp(f.values[VALUE_HUMILITY].description,
                  "Openness") == 0);

    printf("test_strcpy_tranche2: OK\n");
    return 0;
}
