#include "../core/dms_fixed16.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;

static void check(int result, const char *description)
{
    ++checks;
    if (!result) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", description);
    }
}

static void round_trip(long raw)
{
    char text[40];
    long parsed;

    check(dms_format_fixed16(raw, text, sizeof(text)),
          "raw fixed value formatted");
    check(dms_parse_fixed16(text, &parsed),
          "formatted fixed value parsed");
    check(parsed == raw, "exact fixed value round trip");
}

static void parse_expect(const char *text, long expected)
{
    long parsed;
    ++checks;
    if (!dms_parse_fixed16(text, &parsed) || parsed != expected) {
        ++failures;
        fprintf(stderr, "FAIL: parse %s\n", text);
    }
}

int main(void)
{
    unsigned long sample;
    long result;
    char tiny[4];

    parse_expect("0", 0L);
    parse_expect("0.5", 32768L);
    parse_expect("-0.5", -32768L);
    parse_expect("100", 6553600L);
    parse_expect("-32768", -2147483647L - 1L);
    parse_expect("32767.99998", 2147483647L);
    parse_expect("0.00002", 1L);
    parse_expect("-0.00002", -1L);
    parse_expect("1.99999", 131071L);
    parse_expect("+17.125", 1122304L);

    check(!dms_parse_fixed16("32768", &result), "positive overflow");
    check(!dms_parse_fixed16("-32768.00002", &result), "negative overflow");
    check(!dms_parse_fixed16("65535", &result), "large value rejected");
    check(!dms_parse_fixed16("1.234567", &result),
          "more than five decimals rejected");
    check(!dms_parse_fixed16("1,5", &result), "comma never parsed as decimal");
    check(!dms_parse_fixed16("1e3", &result), "exponent rejected");
    check(!dms_parse_fixed16("", &result), "empty rejected");
    check(!dms_parse_fixed16(".", &result), "no digits rejected");
    check(!dms_parse_fixed16(" 1", &result), "leading space rejected");
    check(!dms_parse_fixed16("1 ", &result), "trailing space rejected");
    check(!dms_parse_fixed16("1.2.3", &result), "multiple dots rejected");
    check(!dms_parse_fixed16("1", NULL), "null output rejected");
    check(!dms_parse_fixed16(NULL, &result), "null input rejected");
    check(!dms_format_fixed16(65536L, tiny, sizeof(tiny)),
          "too small output rejected");

    round_trip(0L);
    round_trip(65536L);
    round_trip(-65536L);
    round_trip(2147483647L);
    round_trip(-2147483647L - 1L);
    round_trip(1L);
    round_trip(-1L);
    round_trip(32768L);

    /* Every single fractional pattern in a unit interval must survive. */
    for (sample = 0UL; sample < 65536UL; ++sample) {
        char text[40];
        long parsed;
        long signed_value = (long)sample - 32768L;

        if (!dms_format_fixed16(signed_value, text, sizeof(text)) ||
            !dms_parse_fixed16(text, &parsed) ||
            parsed != signed_value) {
            ++failures;
            fprintf(stderr, "FAIL: raw unit %ld\n", signed_value);
            break;
        }
    }
    ++checks;
    check(failures == 0, "all 65536 fractional samples round-trip");

    if (failures) {
        fprintf(stderr, "FAIL: %d of %d fixed-point tests\n",
                failures, checks);
        return 1;
    }
    printf("PASS: %d fixed-point checks + 65536 fractional round trips\n",
           checks);
    return 0;
}
