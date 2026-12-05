#include "dms_fixed16.h"

#include <stdio.h>
#include <string.h>

/* Five decimal places suffice for an exact round trip: the maximum
   decimal rounding error is 0.000005, below half a 16.16 unit. */
int dms_parse_fixed16(const char *text, long *raw)
{
    unsigned long whole;
    unsigned long fractional;
    unsigned long denominator;
    unsigned long high;
    unsigned long remainder;
    unsigned long scaled_fraction;
    unsigned long magnitude;
    unsigned int digits;
    int negative;
    int found_digit;
    const char *p;

    if (text == NULL || raw == NULL || *text == '\0') {
        return 0;
    }
    p = text;
    negative = 0;
    if (*p == '-' || *p == '+') {
        negative = (*p == '-');
        ++p;
    }

    whole = 0UL;
    found_digit = 0;
    while (*p >= '0' && *p <= '9') {
        found_digit = 1;
        if (whole > 32768UL) {
            return 0;
        }
        whole = whole * 10UL + (unsigned long)(*p - '0');
        if (whole > 32768UL) {
            return 0;
        }
        ++p;
    }

    fractional = 0UL;
    digits = 0U;
    if (*p == '.') {
        ++p;
        while (*p >= '0' && *p <= '9') {
            found_digit = 1;
            if (digits >= 5U) {
                return 0;
            }
            fractional = fractional * 10UL + (unsigned long)(*p - '0');
            ++digits;
            ++p;
        }
    }
    if (!found_digit || *p != '\0') {
        return 0;
    }
    while (digits < 5U) {
        fractional *= 10UL;
        ++digits;
    }

    /* Compute round(fractional * 65536 / 100000) without any 64-bit
       arithmetic and without overflowing 32-bit unsigned long. */
    denominator = fractional / 1000UL;
    high = denominator * 65536UL;
    remainder = (high % 100UL) * 1000UL +
                (fractional % 1000UL) * 65536UL;
    scaled_fraction = high / 100UL +
                      (remainder + 50000UL) / 100000UL;

    /* A rounded fractional part may carry into the integral part. */
    if (scaled_fraction == 65536UL) {
        ++whole;
        scaled_fraction = 0UL;
    }
    if (whole > 32768UL ||
        (whole == 32768UL && (!negative || scaled_fraction != 0UL))) {
        return 0;
    }

    magnitude = whole * 65536UL + scaled_fraction;
    if ((!negative && magnitude > 2147483647UL) ||
        (negative && magnitude > 2147483648UL)) {
        return 0;
    }

    if (negative) {
        *raw = magnitude == 2147483648UL
             ? (-2147483647L - 1L) : -(long)magnitude;
    } else {
        *raw = (long)magnitude;
    }
    return 1;
}

int dms_format_fixed16(long raw, char *text, unsigned int capacity)
{
    unsigned long magnitude;
    unsigned long whole;
    unsigned long fraction;
    unsigned long intermediate;
    unsigned long decimals;
    unsigned long remainder;
    char output[40];
    unsigned int length;

    if (text == NULL || capacity == 0U) {
        return 0;
    }
    magnitude = raw < 0L ? (unsigned long)(-(raw + 1L)) + 1UL
                         : (unsigned long)raw;
    whole = magnitude / 65536UL;
    fraction = magnitude % 65536UL;

    /* Round(fraction * 100000 / 65536), avoiding 32-bit overflow. */
    intermediate = fraction * 1000UL;
    decimals = (intermediate / 65536UL) * 100UL;
    remainder = intermediate % 65536UL;
    decimals += (remainder * 100UL + 32768UL) / 65536UL;
    if (decimals == 100000UL) {
        ++whole;
        decimals = 0UL;
    }

    sprintf(output, "%s%lu.%05lu", raw < 0L ? "-" : "",
            whole, decimals);
    length = (unsigned int)strlen(output);
    if (length + 1U > capacity) {
        text[0] = '\0';
        return 0;
    }
    strcpy(text, output);
    return 1;
}
