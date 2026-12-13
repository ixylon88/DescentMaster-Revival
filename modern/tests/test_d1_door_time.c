#include "../core/dms_d1_resources.h"
#include <stdio.h>

int main(void)
{
    unsigned int state, parts, i, checks = 0U, failures = 0U;
    static const unsigned long times[] = {
        0UL, 1UL, 327680UL, 0x7fffffffUL - 26215UL,
        0x7fffffffUL - 26214UL, 0x7fffffffUL - 26213UL,
        0x7fffffffUL - 13108UL, 0x7fffffffUL - 13107UL,
        0x7fffffffUL - 13106UL, 0x7fffffffUL, 0x80000000UL, 0xffffffffUL
    };
    for (state = 0U; state <= 4U; ++state) {
        for (parts = 0U; parts <= 3U; ++parts) {
            for (i = 0U; i < sizeof(times)/sizeof(times[0]); ++i) {
                unsigned long budget = (state == 2U ? 1UL : parts) * 13107UL;
                int expected = parts >= 1U && parts <= 2U && state <= 3U &&
                    (state == 0U || (times[i] <= 0x7fffffffUL &&
                    0x7fffffffUL - times[i] >= budget));
                ++checks;
                if (!!dms_d1_door_time(times[i], parts, state) != expected) {
                    ++failures;
                    fprintf(stderr, "FAIL: state=%u parts=%u elapsed=%lu\n", state, parts, times[i]);
                }
            }
        }
    }
    printf("%u door time checks, %u failures\n", checks, failures);
    return failures != 0U;
}
