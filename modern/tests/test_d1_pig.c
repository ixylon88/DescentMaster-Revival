#include "../core/dms_d1_pig.h"
#include <stdio.h>
#include <string.h>

static const char fixture[] = "dms-d1-pig-test.tmp";
static int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static int put(FILE *f, long pos, unsigned long value, unsigned int width)
{
    unsigned char b[4];
    unsigned int i;
    for (i = 0U; i < width; ++i) b[i] = (unsigned char)(value >> (8U*i));
    return fseek(f, pos, SEEK_SET) == 0 && fwrite(b, 1U, width, f) == width;
}

static int build(void)
{
    FILE *f = fopen(fixture, "wb");
    unsigned int i;
    int ok;
    if (!f) return 0;
    ok = put(f, 0L, 69132UL, 4U) && put(f, 4L, 584UL, 4U) &&
         put(f, 38440L, 0UL, 4U) && put(f, 57828L, 30UL, 4U) &&
         put(f, 61282L, 28UL, 4U) && put(f, 61750L, 1UL, 4U) &&
         put(f, 61754L, 10UL, 4U) && put(f, 61758L, 4UL, 4U) &&
         put(f, 69132L, 0UL, 4U) && put(f, 69136L, 0UL, 4U);
    for (i = 0U; ok && i < 800U; ++i)
        ok = put(f, 1608L + 26L*i + 22L, 0xffffffffUL, 4U);
    for (i = 0U; ok && i < 70U; ++i)
        ok = put(f, 22916L + 82L*i, i == 65U ? 10UL : 0xffffffffUL, 4U);
    for (i = 0U; ok && i < 30U; ++i)
        ok = put(f, 36464L + 66L*i, i == 25U ? 7UL : 65535UL, 2U);
    if (ok) ok = put(f, 57832L + 115L*15L + 19L, 1UL, 1U) &&
        put(f, 38444L + 486L*17L + 298L, 1UL, 1U) &&
        put(f, 38444L + 486L*23L + 298L, 2UL, 1U) &&
        put(f, 38444L + 486L*29L + 298L, 255UL, 1U);
    return fclose(f) == 0 && ok;
}

/* Robot tests need real, disjoint initial point ranges rather than
   the old normal-render-only EOF fixture. Each root uses one point;
   the descriptor tree is a star. Optional second model for sharing
   and cross-model reference tests. No original geometry is used. */
static int build_robot_models(unsigned int first, unsigned int second)
{
    FILE *f;
    unsigned int i, j, n, models = second ? 2U : 1U;
    long desc, payload = 61754L+734L*models, at, end;
    int ok;
    if (!build()) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    end = payload+22L*(first+second)+6640L;
    ok = put(f, 0L, (unsigned long)end, 4U) &&
        put(f, 38440L, 24UL, 4U) && put(f, 61750L, models, 4U) &&
        put(f, end, 0UL, 4U) && put(f, end+4L, 0UL, 4U);
    for (i = 0U; ok && i < models; ++i) {
        desc = 61754L+734L*i;
        n = i ? second : first;
        ok = put(f, desc, n, 4U) && put(f, desc+4L, 22UL*n, 4U) &&
            put(f, desc+452L, 255UL, 1U);
        for (j = 0U; ok && j < n; ++j) {
            at = payload+22L*j;
            ok = put(f, desc+12L+4L*j, 22UL*j, 4U) &&
                put(f, at, 7UL, 2U) && put(f, at+2L, 1UL, 2U) &&
                put(f, at+4L, j, 2U);
        }
        payload += 22L*n;
    }
    return fclose(f) == 0 && ok;
}

static void mutate(long offset, unsigned long value, unsigned int width)
{
    FILE *f = fopen(fixture, "r+b");
    int ok = f != NULL;
    if (ok) { ok = put(f, offset, value, width); if (fclose(f) != 0) ok = 0; }
    check(ok, "fixture mutation");
}

static void robot_capacity(void)
{
    DmsD1PigMetadata m;
    const long first = 38444L, last_list = first + 302L + 44L*4L;
    mutate(first + 4L, 9UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m) && m.robots == 0U,
          "gun count exceeds capacity, output cleared");
    mutate(first + 4L, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative gun count");
    mutate(first + 4L, 8UL, 4U);
    mutate(first + 111L, 9UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "eight guns, physical submodel boundary");
    mutate(first + 111L, 10UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "active gun submodel outside array");
    mutate(first + 111L, 0UL, 1U);
    mutate(last_list + 2L, 600UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "empty list at physical end");
    mutate(last_list, 1UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "nonempty list at physical end");
    mutate(last_list + 2L, 599UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "last physical joint, declared count not enforced");
    mutate(last_list, 65535UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative list count");
    mutate(last_list, 0UL, 2U);
    mutate(last_list + 2L, 65535UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative list offset");
    mutate(last_list + 2L, 601UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "empty list beyond physical end");
    mutate(first + 4L, 1UL, 4U);
    mutate(first + 111L, 255UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "unused gun and list ignored");
    mutate(first + 302L, 65535UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "first active list checked");
    mutate(first + 4L, 0UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "zero-gun animation lists ignored");
    mutate(first + 486L*29L + 4L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "unused robot slot ignored");
    check(build_robot_models(10U, 0U), "restore fixture after robot capacity tests");
}

static void joint_indices(void)
{
    DmsD1PigMetadata m;
    const long first = 38444L, table = 53028L;
    mutate(first + 4L, 1UL, 4U);
    mutate(first + 302L, 2UL, 2U);
    mutate(first + 304L, 7UL, 2U);
    mutate(table + 7L*8L, 9UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "referenced joint index 9, bit boundary");
    mutate(table + 8L*8L, 10UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m) && m.robots == 0U,
          "referenced index 10, cleared output");
    mutate(table + 8L*8L, 65535UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative referenced joint index");
    mutate(table + 8L*8L, 0UL, 2U);
    mutate(table + 9L*8L, 65535UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "unreferenced joint ignored");
    mutate(first + 306L, 1UL, 2U);
    mutate(first + 308L, 8UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "overlapping lists accepted");
    mutate(first + 308L, 599UL, 2U);
    mutate(table + 599L*8L, 10UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "last physical joint checked");
    mutate(table + 599L*8L, 9UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "last physical joint valid beyond declared count");
    mutate(first + 4L, 0UL, 4U);
    mutate(table + 7L*8L, 65535UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "zero-gun robot list does not mark joints");
    mutate(first + 486L + 4L, 1UL, 4U);
    mutate(first + 486L + 302L, 1UL, 2U);
    mutate(first + 486L + 304L, 7UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "second active robot marks same joint");
    check(build_robot_models(10U, 0U), "restore fixture after joint index tests");
}

static void model_bounds(void)
{
    DmsD1PigMetadata m;
    const long first = 38444L, second = first + 486L, joint = 53028L;
    mutate(first + 4L, 1UL, 4U);
    mutate(61754L, 4UL, 4U);
    mutate(first + 104L, 3UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "gun within four-submodel model");
    mutate(first + 104L, 4UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m) && m.models == 0U,
          "gun outside actual model, cleared output");
    mutate(first + 104L, 0UL, 1U);
    mutate(first + 302L, 1UL, 2U);
    mutate(joint, 3UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "joint at actual model boundary");
    check(m.robot_joint_min[0] == 4U && m.model_submodels[0] == 4U &&
          m.robot_joint_min[1] == 0U && m.model_submodels[1] == 0U,
          "per-robot joint minimum and declared model size");
    mutate(joint, 4UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "joint outside actual model");
    check(m.robot_joint_min[0] == 0U && m.model_submodels[0] == 0U,
          "failed read clears new metadata");
    mutate(joint, 3UL, 2U);
    mutate(first, 1UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "model beyond declared count");
    mutate(first, 85UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "model beyond physical count");
    mutate(first, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative model index");
    mutate(first, 0UL, 4U);
    mutate(second + 4L, 1UL, 4U);
    mutate(second + 104L, 4UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "shared model uses maximum requirement");
    mutate(second + 104L, 2UL, 1U);
    mutate(61754L, 3UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "later smaller requirement cannot erase earlier one");
    mutate(61754L, 4UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "shared model meets maximum requirement");
    mutate(first + 4L, 0UL, 4U);
    mutate(first, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "zero-gun model consumed by morph producer");
    check(build_robot_models(4U, 3U), "two independent morph candidate models");
    mutate(first + 4L, 1UL, 4U);
    mutate(first + 302L, 1UL, 2U);
    mutate(joint, 3UL, 2U);
    mutate(second, 1UL, 4U);
    mutate(second + 4L, 1UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "distinct models keep separate requirements");
    mutate(second + 302L, 1UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "shared joint must fit both models");
    mutate(joint, 2UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "shared joint fits both models");
    check(build_robot_models(10U, 0U), "restore fixture after model bounds tests");
}

static void parent_chains(void)
{
    DmsD1PigMetadata m;
    const long first = 38444L, parents = 61754L + 452L;
    unsigned int i;
    mutate(first + 4L, 1UL, 4U);
    mutate(first + 104L, 3UL, 1U);
    mutate(61754L, 4UL, 4U);
    mutate(parents + 3L, 2UL, 1U);
    mutate(parents + 2L, 1UL, 1U);
    mutate(parents, 255UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "longest chain reaches root, root byte ignored");
    mutate(parents + 1L, 4UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m) && m.models == 0U,
          "ancestor outside actual model, cleared output");
    mutate(parents + 1L, 255UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "ancestor outside physical array");
    mutate(parents + 1L, 1UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "self loop");
    mutate(parents + 1L, 3UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "three-node cycle");
    mutate(first + 104L, 0UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "morph consumes otherwise gun-unreachable cycle");
    mutate(first + 486L + 4L, 1UL, 4U);
    mutate(first + 486L + 104L, 2UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "second robot contributes gun chain");
    mutate(parents + 1L, 0UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "shared model valid again");
    mutate(first + 486L + 4L, 0UL, 4U);
    mutate(parents + 2L, 2UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "morph requires all parent chains even without gun");
    mutate(61754L, 10UL, 4U);
    mutate(first + 104L, 9UL, 1U);
    for (i = 1U; i < 10U; ++i)
        mutate(parents + (long)i, i - 1U, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "nine-edge chain exceeds morph instance stack");
    mutate(parents + 5L, 0UL, 1U);
    mutate(parents + 9L, 0UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "four-edge chains fit five morph contexts");
    mutate(parents + 5L, 4UL, 1U);
    mutate(parents + 9L, 8UL, 1U);
    mutate(parents + 1L, 9UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "nine-node cycle rejected");
    check(build(), "restore fixture after parent chain tests");
}

static void effect_basics(void)
{
    DmsD1PigMetadata m;
    const long first = 28656L, second = first + 130L;
    mutate(first - 4L, 1UL, 4U);
    mutate(first + 4L, 2UL, 4U);
    mutate(first + 8L, 1UL, 4U);
    mutate(first + 90L, 799UL, 2U);
    mutate(first + 92L, 209UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "physical texture boundaries and bitmap zero");
    mutate(first + 90L, 800UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m) && m.textures == 0U,
          "wall target out of range, output cleared");
    mutate(first + 90L, 65535UL, 2U);
    mutate(first + 92L, 210UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "object target out of range");
    mutate(first + 92L, 209UL, 2U);
    mutate(first + 4L, 31UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "too many effect frames");
    mutate(first + 4L, 30UL, 4U);
    mutate(first + 86L, 29UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "last of thirty frames");
    mutate(first + 86L, 30UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "initial frame outside clip");
    mutate(first + 86L, 0UL, 4U);
    mutate(first + 8L, 0UL, 4U);
    mutate(first + 94L, 4UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "stopped clip can restart");
    mutate(first + 8L, 0x80000000UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative frame duration");
    mutate(first + 8L, 0x7fffffffUL, 4U);
    mutate(first + 76L, 1UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "last frame exceeds actual bitmap count");
    mutate(69132L, 1UL, 4U);
    mutate(69156L, 0UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "last registered bitmap inclusive");
    mutate(first + 4L, 1UL, 4U);
    mutate(first + 76L, 65535UL, 2U);
    mutate(second + 90L, 800UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "unused frame and undeclared clip ignored");
    mutate(first + 92L, 65535UL, 2U);
    mutate(first + 4L, 0xffffffffUL, 4U);
    mutate(first + 8L, 0UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "no destination, direct animation not consumed");
    check(build(), "restore fixture after effect checks");
}

static void critical_effects(void)
{
    DmsD1PigMetadata m;
    const long a = 28656L, b = a + 130L;
    mutate(a - 4L, 2UL, 4U);
    mutate(a + 4L, 1UL, 4U);
    mutate(a + 8L, 1UL, 4U);
    mutate(a + 92L, 65535UL, 2U);
    mutate(a + 98L, 1UL, 4U);
    mutate(b + 90L, 65535UL, 2U);
    mutate(b + 92L, 65535UL, 2U);
    mutate(b + 4L, 1UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "static forward critical target, no duration consumed");
    mutate(b + 86L, 30UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "critical target current index outside physical frames");
    mutate(b + 86L, 29UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "static target physical current frame, not declared count");
    mutate(b + 76L, 1UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "critical current bitmap outside directory");
    mutate(b + 76L, 0UL, 2U);
    mutate(b + 4L, 31UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "wall preloading checks target frame range");
    mutate(a + 90L, 65535UL, 2U);
    mutate(a + 92L, 0UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "object substitution does not preload alternate frame list");
    mutate(a + 94L, 1UL, 4U);
    mutate(a + 98L, 60UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "critical object source skips alternate substitution");
    mutate(a + 90L, 0UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "wall preload consumes positive link even for critical source");
    mutate(a + 98L, 0xfffffffeUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "critical source with negative link skips both consumers");
    mutate(a + 94L, 4UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "stopped source can restart and consume invalid link");
    mutate(a + 98L, 2UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "alternate beyond declared count");
    mutate(a + 98L, 1UL, 4U);
    mutate(b + 4L, 2UL, 4U);
    mutate(b + 86L, 0UL, 4U);
    mutate(b + 20L, 1UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "paging checks unselected declared bitmap");
    mutate(b + 20L, 0UL, 2U);
    mutate(b + 4L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "negative static frame count makes paging loop empty");
    mutate(a + 98L, 0UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "self alternate is not recursion");
    mutate(a + 98L, 1UL, 4U);
    mutate(b + 90L, 0UL, 2U);
    mutate(b + 4L, 1UL, 4U);
    mutate(b + 8L, 1UL, 4U);
    mutate(b + 98L, 0UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "two direct alternates can form a cycle");
    check(build(), "restore fixture after critical effect checks");
}

static void destruction_paging(void)
{
    DmsD1PigMetadata m;
    const long a = 28656L, b = a + 130L;
    mutate(a - 4L, 2UL, 4U);
    mutate(a + 4L, 1UL, 4U);
    mutate(a + 8L, 1UL, 4U);
    mutate(a + 92L, 65535UL, 2U);
    mutate(a + 98L, 0xffffffffUL, 4U);
    mutate(b + 90L, 65535UL, 2U);
    mutate(b + 92L, 65535UL, 2U);
    mutate(a + 102L, 583UL, 4U);
    mutate(a + 106L, 69UL, 4U);
    mutate(a + 110L, 1UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "paging accepts last declared texture and physical Vclip");
    mutate(8L + 2L*583L, 1UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m) && m.textures == 0U,
          "destroyed texture mapping exceeds directory, output cleared");
    mutate(8L + 2L*583L, 0UL, 2U);
    mutate(a + 102L, 584UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "destroyed texture outside declared range");
    mutate(a + 102L, 0xfffffffeUL, 4U);
    mutate(a + 106L, 70UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "destruction Vclip beyond physical array");
    mutate(a + 106L, 65UL, 4U);
    mutate(22912L + 82L*65L + 18L, 1UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "paged Vclip frame bitmap checked");
    mutate(22912L + 82L*65L + 18L, 0UL, 2U);
    mutate(a + 106L, 0x80000000UL, 4U);
    mutate(a + 110L, 2UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "destruction Eclip beyond declared count");
    mutate(a + 110L, 1UL, 4U);
    mutate(b + 4L, 31UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "static destruction target paging overflow");
    mutate(b + 4L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "negative paging links and empty frame loop");
    mutate(a + 90L, 65535UL, 2U);
    mutate(a + 92L, 0UL, 2U);
    mutate(a + 102L, 800UL, 4U);
    mutate(a + 106L, 70UL, 4U);
    mutate(a + 110L, 60UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "object-only effect has no destruction paging consumer");
    check(build(), "restore fixture after destruction paging checks");
}

static void monitor_hit(void)
{
    DmsD1PigMetadata m;
    const long a = 28656L, b = a + 130L, tex = 1608L + 26L + 22L;
    mutate(a - 4L, 2UL, 4U);
    mutate(tex, 0UL, 4U);
    mutate(a + 90L, 65535UL, 2U);
    mutate(a + 92L, 65535UL, 2U);
    mutate(a + 102L, 2UL, 4U);
    mutate(a + 106L, 65UL, 4U);
    mutate(a + 110L, 1UL, 4U);
    mutate(22912L + 82L*65L, 1UL, 4U);
    mutate(b + 4L, 1UL, 4U);
    mutate(b + 8L, 1UL, 4U);
    mutate(b + 90L, 3UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "texture-linked source need not animate directly");
    mutate(a + 106L, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m) && m.textures == 0U,
          "monitor explosion must reference a Vclip");
    mutate(a + 106L, 65UL, 4U);
    mutate(22912L + 82L*65L, 0UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "explosion lifetime must be positive");
    mutate(22912L + 82L*65L, 1UL, 4U);
    mutate(a + 102L, 0UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "destroyed texture cannot be zero");
    mutate(a + 102L, 2UL, 4U);
    mutate(10L, 1UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "hit source bitmap outside directory");
    mutate(10L, 0UL, 2U);
    mutate(b + 90L, 0UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "one-shot target requires nonzero wall texture");
    mutate(a + 110L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "direct destruction without one-shot");
    mutate(a + 110L, 0xfffffffeUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative non-sentinel runtime link rejected");
    mutate(a + 110L, 0xffffffffUL, 4U);
    mutate(tex, 2UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "texture links must name declared effects");
    mutate(tex, 0xffffffffUL, 4U);
    mutate(a + 106L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "unlinked nonanimating source is ignored");
    mutate(1608L + 22L, 0UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "orientation bits can select texture zero");
    mutate(a + 102L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "linked nondestructible source ignores explosion");
    check(build(), "restore fixture after monitor hit checks");
}

static void sound_bounds(void)
{
    DmsD1PigMetadata m, zero;
    const long normal = 69132L - 6640L + 1824L, alt = normal + 250L, directory = 69132L;
    const long first = directory + 8L + 17L;
    const long payload = first + 2L*20L;
    memset(&zero, 0, sizeof(zero));
    mutate(22658L, 250UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m),
          "early alternate invalid but overwritten by valid final mapping");
    mutate(22658L, 0UL, 1U);
    mutate(normal + 249L, 255UL, 1U);
    mutate(alt, 249UL, 1U);
    mutate(alt + 249L, 255UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m),
          "logical 249 and alternate omission, ordinary mapping unrestricted");
    mutate(alt, 250UL, 1U);
    memset(&m, 255, sizeof(m));
    check(!dms_d1_pig_metadata(fixture, &m) && memcmp(&m, &zero, sizeof(m)) == 0,
          "first alternate out of physical table even with no sounds, output cleared");
    mutate(alt, 0UL, 1U);
    mutate(alt + 249L, 254UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "last alternate out of physical table");
    mutate(alt + 249L, 255UL, 1U);

    mutate(directory, 1UL, 4U);
    mutate(directory + 4L, 2UL, 4U);
    mutate(payload + 2L, 0UL, 1U);
    mutate(first + 8L, 3UL, 4U);
    mutate(first + 12L, 0xffffffffUL, 4U);
    mutate(first + 16L, 0UL, 4U);
    mutate(first + 20L + 16L, 3UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m),
          "sound headers follow bitmap directory, exact EOF and zero-length end accepted");
    mutate(first + 8L, 4UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "sound length exceeds payload");
    mutate(first + 8L, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative sound length");
    mutate(first + 8L, 3UL, 4U);
    mutate(first + 16L, 0x80000000UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative relative offset");
    mutate(first + 16L, 1UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "nonnegative span crosses EOF");
    mutate(first + 16L, 0UL, 4U);
    mutate(first + 20L + 16L, 4UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "zero-length offset beyond EOF");
    mutate(first + 20L + 16L, 0UL, 4U);
    mutate(first + 20L + 8L, 3UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "overlapping bounded spans not rejected");
    mutate(directory + 4L, 3UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "truncated sound directory");

    check(build(), "restore fixture before sound count boundary");
    mutate(directory + 4L, 250UL, 4U);
    mutate(directory + 8L + 250L*20L - 1L, 0UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "250 physical sound records accepted");
    mutate(directory + 4L, 251UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "251 physical sound records rejected");
    check(build(), "restore fixture after sound checks");
}

static void explosion_payload(void)
{
    DmsD1PigMetadata m, base, zero;
    DmsD1ExplosionMetadata e, empty;
    const long directory = 61754L + 734L + 22L + 6640L;
    const long first = 38444L + 116L, last = first + 486L*29L;
    const long ship = directory - 6640L + 1684L;
    const long normal = directory - 6640L + 1824L, alt = normal + 250L;
    memset(&zero, 0, sizeof(zero)); memset(&empty, 0, sizeof(empty));
    check(build_robot_models(1U, 0U), "explosion payload fixture");
    mutate(first, 69UL, 2U); mutate(first+2L, 249UL, 2U);
    mutate(last, 65534UL, 2U); mutate(last+2L, 32768UL, 2U);
    mutate(ship, 70UL, 4U);
    mutate(normal+249L, 249UL, 1U);
    mutate(alt+249L, 255UL, 1U);
    check(dms_d1_pig_metadata(fixture, &base) &&
          dms_d1_pig_metadata_with_explosion(fixture, &m, &e) &&
          memcmp(&base, &m, sizeof(m)) == 0, "extension keeps base metadata");
    check(e.robot_exp2_vclip[0] == 69U && e.robot_exp2_sound_ok[0],
          "declared robot last clip/logical sound");
    check(e.robot_exp2_vclip[29] == 2U && e.robot_exp2_sound_ok[29],
          "undeclared robot negative selector and silent sound");
    check(e.player_exp_vclip == 255U, "positive player clip 70 is not truncated");
    mutate(ship, 0x80000000UL, 4U);
    mutate(first, 256UL, 2U); mutate(last, 70UL, 2U);
    mutate(first+2L, 250UL, 2U); mutate(last+2L, 249UL, 2U);
    mutate(normal+249L, 250UL, 1U);
    check(dms_d1_pig_metadata_with_explosion(fixture, &m, &e),
          "unconsumed bad explosion references do not reject PIG");
    check(e.player_exp_vclip == 2U && e.robot_exp2_vclip[0] == 255U &&
          e.robot_exp2_vclip[29] == 255U, "signed fallback and no narrowing");
    check(!e.robot_exp2_sound_ok[0] && !e.robot_exp2_sound_ok[29],
          "logical bound and non-omittable normal physical bound");
    mutate(normal+249L, 249UL, 1U); mutate(alt+249L, 1UL, 1U);
    mutate(normal+1L, 255UL, 1U);
    check(dms_d1_pig_metadata_with_explosion(fixture, &m, &e) &&
          !e.robot_exp2_sound_ok[29], "alternate maps to unsafe physical sound");
    mutate(alt+249L, 255UL, 1U);
    mutate(22408L+249L, 255UL, 1U);
    check(dms_d1_pig_metadata_with_explosion(fixture, &m, &e) &&
          e.robot_exp2_sound_ok[29], "overwritten early map and low-memory omission");
    mutate(alt+249L, 250UL, 1U);
    memset(&m, 255, sizeof(m)); memset(&e, 255, sizeof(e));
    check(!dms_d1_pig_metadata_with_explosion(fixture, &m, &e) &&
          memcmp(&m, &zero, sizeof(m)) == 0 &&
          memcmp(&e, &empty, sizeof(e)) == 0, "failure clears both summaries");
    check(build(), "restore after secondary explosion tests");
}

static void active_sound_references(void)
{
    DmsD1PigMetadata m, zero;
    const long a = 28656L, b = a + 130L, tex = 1608L + 22L;
    const long normal = 69132L - 6640L + 1824L, alt = normal + 250L, v = 22912L + 82L*65L;
    memset(&zero, 0, sizeof(zero));
    mutate(a - 4L, 2UL, 4U);
    mutate(a + 90L, 65535UL, 2U);
    mutate(a + 92L, 65535UL, 2U);
    mutate(b + 90L, 65535UL, 2U);
    mutate(b + 92L, 65535UL, 2U);
    mutate(a + 102L, 0xffffffffUL, 4U);
    mutate(a + 118L, 249UL, 4U);
    mutate(normal + 249L, 249UL, 1U);
    mutate(alt + 249L, 255UL, 1U);
    mutate(tex, 0UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m),
          "texture zero, last logical/physical slot, no registered samples, low-memory omission");
    mutate(22408L + 249L, 255UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "invalid early active sound overwritten");
    mutate(22408L + 249L, 0UL, 1U);
    mutate(normal + 249L, 250UL, 1U);
    memset(&m, 255, sizeof(m));
    check(!dms_d1_pig_metadata(fixture, &m) && memcmp(&m, &zero, sizeof(m)) == 0,
          "out-of-bounds normal result despite alternate omission, output cleared");
    mutate(normal + 249L, 255UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "normal 255 is not an omission");
    mutate(a + 118L, 250UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "first logical index out of bounds");
    mutate(a + 118L, 255UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "logical 255 is not an omission");
    mutate(a + 118L, 0x7fffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "largest positive Eclip sound");
    mutate(a + 118L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "negative sentinel skips mapping");
    mutate(a + 118L, 0xfffffffeUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "other negative sound skips translation");
    mutate(a + 118L, 0x80000000UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "minimum signed 32-bit sound skips translation");
    mutate(a + 118L, 0UL, 4U);
    mutate(alt, 249UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "alternate resolves through normal table, not recursively through alt");
    mutate(normal + 249L, 249UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "valid alternate physical boundary");
    mutate(normal + 249L, 254UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "low-memory alone out of bounds");
    mutate(alt, 255UL, 1U);
    mutate(b + 118L, 250UL, 4U);
    mutate(a + 16L, 250UL, 2U);
    mutate(v + 16L, 250UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "unlinked effect, embedded and unused Vclip sounds ignored");
    mutate(a + 118L, 250UL, 4U);
    mutate(tex, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "unlinked initially invalid sound ignored");
    mutate(a + 118L, 0xffffffffUL, 4U);
    mutate(tex, 0UL, 4U);
    mutate(a + 102L, 1UL, 4U);
    mutate(a + 106L, 65UL, 4U);
    mutate(a + 110L, 0xffffffffUL, 4U);
    mutate(v, 1UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "active explosion logical 250 rejected");
    mutate(v + 16L, 0x7fffUL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "maximum signed 16-bit explosion sound rejected");
    mutate(v + 16L, 0xffffUL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "explosion sentinel accepted");
    mutate(v + 16L, 0xfffeUL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "other negative explosion sound accepted");
    mutate(v + 16L, 0x8000UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "minimum signed 16-bit explosion sound accepted");
    mutate(v + 16L, 249UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "active explosion normal result 254");
    mutate(normal + 249L, 249UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "explosion physical boundary accepted with zero records");
    /* Vclip 65 is intentionally outside the declared count, but defined.
       Paging alone does not consume its sound ID. */
    mutate(v + 16L, 250UL, 2U);
    mutate(a + 102L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "nondestructible source does not play Vclip");
    mutate(a + 90L, 1UL, 2U);
    mutate(a + 4L, 1UL, 4U);
    mutate(a + 8L, 1UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "paged explosion Vclip sound not consumed");
    check(build(), "restore fixture after active sound checks");
}

static void bitmap_bounds(void)
{
    DmsD1PigMetadata m, zero;
    const long d = 69132L, h = d+8L, p = h+3L*17L;
    const long xlat = d-3600L, a = 28656L, b = a+130L;
    memset(&zero, 0, sizeof(zero));
    mutate(d, 3UL, 4U);
    mutate(p+4095L, 0UL, 1U);
    mutate(h+9L, 64UL, 1U);
    mutate(h+10L, 64UL, 1U);
    mutate(h+17L+9L, 8UL, 1U);
    mutate(h+17L+10L, 8UL, 1U);
    mutate(h+34L+9L, 64UL, 1U);
    mutate(h+34L+10L, 64UL, 1U);
    mutate(8L, 1UL, 2U);
    mutate(xlat+2L, 3UL, 2U);
    mutate(xlat+6L, 2UL, 2U);
    mutate(xlat, 65535UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "wall primary and low target, one hop only, placeholder bypass");
    mutate(xlat+2L, 0UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "bitmap zero low-memory placeholder accepted");
    mutate(xlat+2L, 4UL, 2U);
    memset(&m, 255, sizeof(m));
    check(!dms_d1_pig_metadata(fixture, &m) && memcmp(&m, &zero, sizeof(m)) == 0,
          "unregistered low-memory target rejected, output cleared");
    mutate(xlat+2L, 1800UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "out-of-bounds low-memory target rejected");
    mutate(xlat+2L, 2UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "non-wall shape cannot substitute for wall");
    mutate(xlat+2L, 3UL, 2U);
    mutate(h+10L, 63UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "normal wall height must be 64");
    mutate(h+10L, 64UL, 1U);
    mutate(h+8L, 128UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "large-width flag changes wall dimensions");
    mutate(h+8L, 64UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "animated-name flag does not change dimensions");
    mutate(h+13L, 1UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "raw wall span crosses EOF");
    mutate(h+13L, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative bitmap offset");
    mutate(h+13L, 0UL, 4U);
    mutate(h+17L+13L, 4096UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "unused raw bitmap still has bounded span");
    mutate(h+17L+9L, 0UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "unused zero-width raw span at EOF is bounded");
    mutate(h+17L+13L, 4097UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "empty raw span beyond EOF");
    mutate(h+17L+13L, 4092UL, 4U);
    mutate(h+17L+11L, 8UL, 1U);
    mutate(p+4092L, 4UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "RLE size word at EOF missing declared rows");
    mutate(h+17L+10L, 0UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "zero-height RLE block with only size word");
    mutate(p+4092L, 3UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "RLE size less than own word");
    mutate(p+4092L, 5UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "RLE span crosses EOF");
    mutate(p+4092L, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "negative RLE size");
    mutate(h+17L+13L, 4093UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "truncated RLE length word");
    mutate(h+17L+13L, 4092UL, 4U);
    mutate(p+4092L, 4UL, 4U);
    /* A shape-invalid bitmap can remain object-only or paging-only. */
    mutate(a-4L, 2UL, 4U);
    mutate(a+4L, 1UL, 4U);
    mutate(a+8L, 1UL, 4U);
    mutate(a+90L, 65535UL, 2U);
    mutate(a+92L, 0UL, 2U);
    mutate(a+98L, 0xffffffffUL, 4U);
    mutate(a+18L, 2UL, 2U);
    mutate(b+90L, 65535UL, 2U);
    mutate(b+92L, 65535UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "object-only effect may use non-wall bitmap");
    mutate(a+90L, 0UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "direct wall frame must be 64x64");
    mutate(a+18L, 1UL, 2U);
    mutate(a+98L, 1UL, 4U);
    mutate(b+4L, 2UL, 4U);
    mutate(b+18L, 1UL, 2U);
    mutate(b+20L, 2UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "static alternate only current frame is wall candidate");
    mutate(b+86L, 1UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "static alternate current frame shape checked");
    mutate(a+94L, 1UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "critical source only pages alternate, does not substitute");
    mutate(a+94L, 0UL, 4U);
    mutate(b+86L, 0UL, 4U);
    mutate(b+92L, 1UL, 2U);
    mutate(b+8L, 1UL, 4U);
    mutate(b+98L, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "advancing object target all frames checked when wall substitution possible");
    mutate(b+20L, 1UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "advancing object target valid after targeted reread");
    mutate(a+90L, 65535UL, 2U);
    mutate(b+90L, 1UL, 2U);
    mutate(b+98L, 0UL, 4U);
    mutate(a+18L, 2UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "backward wall substitution checks advancing object target");
    mutate(a+18L, 1UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "backward advancing object target valid");
    check(build(), "restore fixture after bitmap bounds");

    /* More than one header block; the sound directory must still be
       read from exactly the right position after RLE length seeks. */
    mutate(d, 17UL, 4U);
    mutate(d+4L, 1UL, 4U);
    mutate(h+9L, 1UL, 1U);
    mutate(h+10L, 1UL, 1U);
    mutate(h+11L, 8UL, 1U);
    mutate(h+16L*17L+9L, 1UL, 1U);
    mutate(h+16L*17L+10L, 1UL, 1U);
    mutate(h+16L*17L+11L, 8UL, 1U);
    mutate(h+16L*17L+13L, 7UL, 4U);
    mutate(h+17L*17L+20L, 7UL, 4U);
    mutate(h+17L*17L+20L+4L, 2UL, 1U);
    mutate(h+17L*17L+20L+5L, 0xe007UL, 2U);
    mutate(h+17L*17L+20L+7L, 7UL, 4U);
    mutate(h+17L*17L+20L+11L, 2UL, 1U);
    mutate(h+17L*17L+20L+12L, 0xe008UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "RLE in both blocks, sound header restored");
    mutate(h+17L*17L+8L, 15UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "sound span still checked after final bitmap block");
    check(build(), "restore fixture after directory block checks");
}

/* Prepare one unreferenced compressed bitmap; data is synthetic and
   can be structurally valid without being a useful image. */
static int rle_fixture(unsigned int width, unsigned int height,
    const unsigned char *block, unsigned int len)
{
    FILE *f;
    int ok;
    if (!build()) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    ok = put(f, 69132L, 1UL, 4U) &&
        put(f, 69140L+8L, width >= 256U ? 128UL : 0UL, 1U) &&
        put(f, 69140L+9L, width & 255U, 1U) &&
        put(f, 69140L+10L, height, 1U) &&
        put(f, 69140L+11L, 8UL, 1U) &&
        put(f, 69140L+13L, 0UL, 4U) &&
        fseek(f, 69157L, SEEK_SET) == 0 &&
        fwrite(block, 1U, len, f) == len;
    return fclose(f) == 0 && ok;
}

static void rle_trial(unsigned int width, unsigned int height,
    const unsigned char *block, unsigned int len, int accepted, const char *label)
{
    DmsD1PigMetadata m, zero;
    memset(&m, 255, sizeof(m));
    memset(&zero, 0, sizeof(zero));
    if (!rle_fixture(width, height, block, len)) {
        check(0, "build RLE fixture");
        return;
    }
    check(dms_d1_pig_metadata(fixture, &m) == accepted &&
        (accepted || memcmp(&m, &zero, sizeof(m)) == 0), label);
}

static void rle_bounds(void)
{
    /* Illustrations in the research report: 8x2, 16x1 respectively. */
    unsigned char two[] = {15,0,0,0,6,3,7,230,42,225,224,224,232,255,224};
    unsigned char groups[] = {12,0,0,0,7,232,17,228,34,228,51,224};
    unsigned char empty[] = {4,0,0,0};
    unsigned char zero[] = {6,0,0,0,1,224};
    unsigned char exact[] = {8,0,0,0,3,225,224,224};
    unsigned char noncanonical[] = {10,0,0,0,5,4,4,225,4,224};
    unsigned char wide[40], full[260];
    unsigned int i;

    rle_trial(8U, 2U, two, sizeof(two), 1, "diagram 8x2 valid");
    rle_trial(16U, 1U, groups, sizeof(groups), 1, "diagram 16x1 valid");
    rle_trial(8U, 2U, two, sizeof(two)-1U, 0, "RLE truncated at EOF");
    rle_trial(7U, 2U, two, sizeof(two), 0, "decoded run exceeds width");
    rle_trial(9U, 2U, two, sizeof(two), 0, "decoded row too short");
    rle_trial(8U, 3U, two, sizeof(two), 0, "row count changed");
    two[4] = 7U; two[5] = 2U;
    rle_trial(8U, 2U, two, sizeof(two), 0, "shifted row boundary same block size");
    two[4] = 0U; two[5] = 9U;
    rle_trial(8U, 2U, two, sizeof(two), 0, "zero row length same block size");
    two[4] = 6U; two[5] = 4U;
    rle_trial(8U, 2U, two, sizeof(two), 0, "row sum exceeds size");
    two[5] = 2U;
    rle_trial(8U, 2U, two, sizeof(two), 0, "row sum short of size");
    two[5] = 3U; two[11] = 225U;
    rle_trial(8U, 2U, two, sizeof(two), 0, "missing run operand at row boundary");
    two[11] = 7U;
    rle_trial(9U, 2U, two, sizeof(two), 0, "no end marker after exact width");
    two[11] = 224U; two[12] = 224U;
    rle_trial(8U, 2U, two, sizeof(two), 0, "early terminator in second row");
    two[12] = 232U;
    rle_trial(8U, 2U, two, sizeof(two), 1, "restored two rows");
    rle_trial(1U, 1U, exact, sizeof(exact), 1, "E0 run value not marker");
    exact[6] = 255U;
    rle_trial(1U, 1U, exact, sizeof(exact), 1, "FF run value");
    exact[5] = 255U;
    rle_trial(31U, 1U, exact, sizeof(exact), 1, "maximum run count");
    rle_trial(0U, 0U, empty, sizeof(empty), 1, "zero height structural case");
    rle_trial(0U, 1U, empty, sizeof(empty), 0, "missing row table");
    rle_trial(0U, 1U, zero, sizeof(zero), 1, "zero width marker-only row");
    rle_trial(1U, 1U, zero, sizeof(zero), 0, "marker-only positive width");
    rle_trial(3U, 1U, noncanonical, sizeof(noncanonical), 1,
        "valid noncanonical encoding larger than raw");
    /* 511 pixels: sixteen runs of 31, then 15, then marker. */
    memset(wide, 0, sizeof(wide));
    wide[0] = 40U; wide[4] = 35U;
    for (i = 0U; i < 16U; ++i) wide[5U+2U*i] = 255U;
    wide[37] = 239U; wide[39] = 224U;
    rle_trial(511U, 1U, wide, sizeof(wide), 1, "wide 511 pixel row");
    rle_trial(510U, 1U, wide, sizeof(wide), 0, "wide row count mismatch");
    /* One row with the maximum 255 encoded bytes. */
    memset(full, 0, sizeof(full));
    full[0] = 4U; full[1] = 1U; full[4] = 255U; full[259] = 224U;
    rle_trial(254U, 1U, full, sizeof(full), 1, "maximum encoded row length");
    full[259] = 225U;
    rle_trial(254U, 1U, full, sizeof(full), 0, "run operand absent at 255 byte limit");
    check(build(), "restore fixture after RLE validation");
}

static void object_bitmap_bounds(void)
{
    DmsD1PigMetadata m, zero;
    const long d = 69870L, h = d+8L, p = h+4L*17L, tail = d-6640L;
    const long obj = tail+840L, ptr = tail+1260L, xlat = d-3600L;
    const long a = 28656L, b = a+130L, c = b+130L;
    const long model_a = 61754L+730L, model_b = 62488L+730L;
    unsigned int i;
    memset(&zero, 0, sizeof(zero));
    /* Two models, both can consume O[5] through separate pointers.
       Four raw bitmaps share a legal physical span; 4 is non-square. */
    mutate(0L, (unsigned long)d, 4U);
    mutate(61750L, 2UL, 4U);
    mutate(62488L, 1UL, 4U);
    mutate(62492L, 4UL, 4U);
    mutate(d, 4UL, 4U);
    mutate(p+4095L, 0UL, 1U);
    for (i = 0U; i < 4U; ++i) {
        mutate(h+17L*i+9L, i == 3U ? 8UL : 64UL, 1U);
        mutate(h+17L*i+10L, 64UL, 1U);
        mutate(xlat+2L*(i+1U), i+1U, 2U);
    }
    mutate(xlat, 65535UL, 2U);
    mutate(model_a+1L, 65535UL, 2U);
    mutate(ptr, 65535UL, 2U);
    mutate(obj, 65535UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "zero model count ignores first and unused tables");
    mutate(model_a, 1UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "positive count with first sentinel");
    mutate(model_a+1L, 210UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "first pointer outside physical array");
    mutate(model_a+1L, 209UL, 2U);
    mutate(ptr+418L, 209UL, 2U);
    mutate(obj+418L, 0UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "last pointer and object slot, built-in bitmap");
    mutate(model_a, 2UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "slice crosses pointer end");
    mutate(model_a+1L, 160UL, 2U);
    mutate(model_a, 50UL, 1U);
    /* The 49 other pointers point to slot zero. */
    mutate(obj, 0UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "fifty textures ending at physical boundary");
    mutate(model_a, 51UL, 1U);
    mutate(model_a+1L, 0UL, 2U);
    mutate(ptr, 5UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "fifty-one textures exceed temporary list");
    mutate(model_a, 1UL, 1U);
    mutate(ptr, 210UL, 2U);
    memset(&m, 255, sizeof(m));
    check(!dms_d1_pig_metadata(fixture, &m) && memcmp(&m, &zero, sizeof(m)) == 0,
          "used pointer out of range and output cleared");
    mutate(ptr, 5UL, 2U);
    mutate(ptr+2L, 5UL, 2U);
    mutate(ptr+4L, 65535UL, 2U);
    mutate(obj+12L, 65535UL, 2U);
    mutate(model_b, 1UL, 1U);
    mutate(model_b+1L, 1UL, 2U);
    mutate(obj+10L, 1UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "shared object entry and unused invalid pointer/bitmap");
    mutate(obj+10L, 5UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "consumed object bitmap beyond directory");
    mutate(obj+10L, 1800UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "consumed bitmap outside physical array");
    mutate(obj+10L, 4UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "initial object texture requires 64x64");
    mutate(obj+10L, 1UL, 2U);
    mutate(xlat+2L, 2UL, 2U);
    mutate(xlat+4L, 4UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "model low-memory translation exactly one hop");
    mutate(xlat+2L, 4UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "model low-memory non-square target");
    mutate(xlat+2L, 5UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "model low-memory target unregistered");
    mutate(xlat+2L, 1800UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "model low-memory target out of physical range");
    mutate(xlat+2L, 0UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "model low-memory placeholder does not follow xlat[0]");
    mutate(xlat+2L, 1UL, 2U);
    mutate(xlat+4L, 2UL, 2U);
    /* Direct frames, static critical current, advancing alternate,
       a critical source, and a destination used only by paging. */
    mutate(a-4L, 3UL, 4U);
    for (i = 0U; i < 3U; ++i) {
        long e = a+130L*i;
        mutate(e+4L, 2UL, 4U);
        mutate(e+8L, 1UL, 4U);
        mutate(e+90L, 65535UL, 2U);
        mutate(e+92L, 65535UL, 2U);
        mutate(e+98L, 0xffffffffUL, 4U);
        mutate(e+18L, 2UL, 2U);
        mutate(e+20L, 4UL, 2U);
    }
    mutate(a+92L, 6UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "unconsumed object effect frame needs no 64x64 shape");
    mutate(a+92L, 5UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "all consumed direct frames require 64x64");
    mutate(a+20L, 3UL, 2U);
    mutate(xlat+6L, 4UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "consumed effect frame translation shape");
    mutate(xlat+6L, 3UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "all direct model frames valid");
    mutate(a+98L, 1UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "static object alternate ignores other frames");
    mutate(b+86L, 1UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "static alternate current frame shape");
    mutate(a+94L, 1UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "critical source skips substitution");
    mutate(a+94L, 0UL, 4U);
    mutate(b+86L, 0UL, 4U);
    mutate(b+92L, 6UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "advancing alternate writes unused slot but all frames substitute");
    mutate(b+20L, 3UL, 2U);
    check(dms_d1_pig_metadata(fixture, &m), "advancing alternate all frames valid");
    mutate(a+98L, 0xffffffffUL, 4U);
    mutate(b+92L, 5UL, 2U);
    mutate(b+98L, 0UL, 4U);
    mutate(a+92L, 6UL, 2U);
    mutate(a+20L, 4UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "backward critical link all advancing frames checked");
    mutate(b+98L, 2UL, 4U);
    mutate(a+20L, 3UL, 2U);
    mutate(c+86L, 0UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "different static alternate current valid");
    mutate(c+86L, 1UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "different static alternate current invalid");
    mutate(model_a, 0UL, 1U);
    check(!dms_d1_pig_metadata(fixture, &m), "second model still consumes shared effect");
    mutate(model_b, 0UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m), "no model consumes object effect texture");
    check(build(), "restore fixture after object bitmap bounds");
}

/* Reuse the metadata fixture with one independent, zero-filled
   model stream and a relocated fixed tail/directory. */
static int polygon_payload(unsigned long size, unsigned int roots,
    unsigned int textures)
{
    FILE *f;
    long d = 62488L + (long)size + 6640L;
    int ok;
    if (!build()) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    ok = put(f, 0L, (unsigned long)d, 4U) &&
        put(f, 61754L, roots, 4U) && put(f, 61758L, size, 4U) &&
        put(f, 61754L+730L, textures, 1U) &&
        put(f, d, 0UL, 4U) && put(f, d+4L, 0UL, 4U);
    return fclose(f) == 0 && ok;
}

static int polygon_result(int expected)
{
    DmsD1PigMetadata m, zero;
    memset(&m, 255, sizeof(m));
    memset(&zero, 0, sizeof(zero));
    if (dms_d1_pig_metadata(fixture, &m) != expected) return 0;
    return expected || memcmp(&m, &zero, sizeof(m)) == 0;
}

/* 64 consecutive sorts: each adds two distinct later EOF targets,
   except optionally the last one shares a target. The smallest
   pending address is always the next sort/continuation. */
static int polygon_frontier(int shared)
{
    FILE *f;
    unsigned int i, child, pc;
    int ok = polygon_payload(2306UL, 1U, 0U);
    if (!ok) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    for (i = 0U; ok && i < 64U; ++i) {
        pc = 32U*i;
        child = 2050U+4U*i-pc;
        ok = put(f, 62488L+pc, 4UL, 2U) &&
            put(f, 62488L+pc+28L, child, 2U) &&
            put(f, 62488L+pc+30L, child+(shared && i==63U ? 0U : 2U), 2U);
    }
    return fclose(f) == 0 && ok;
}

static int polygon_work_budget(unsigned long count)
{
    FILE *f;
    unsigned long i;
    const unsigned char glow[4] = {8U,0U,0U,0U};
    int ok = polygon_payload(4UL*count+2UL, 1U, 0U);
    if (!ok) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    ok = fseek(f, 62488L, SEEK_SET) == 0;
    for (i = 0UL; ok && i < count; ++i)
        ok = fwrite(glow, 1U, sizeof(glow), f) == sizeof(glow);
    return fclose(f) == 0 && ok;
}

static void polygon_commands(void)
{
    const long p = 62488L, desc = 61754L;
    unsigned int i;
    /* The synthetic SVG's exact 186-byte stream. */
    check(polygon_payload(186UL, 1U, 1U), "polygon diagram fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 3UL, 2U);
    mutate(p+40L, 4UL, 2U);
    mutate(p+68L, 34UL, 2U);
    mutate(p+70L, 72UL, 2U);
    mutate(p+74L, 2UL, 2U);
    mutate(p+76L, 3UL, 2U);
    mutate(p+106L, 1UL, 2U);
    mutate(p+108L, 2UL, 2U);
    mutate(p+112L, 3UL, 2U);
    mutate(p+114L, 3UL, 2U);
    mutate(p+144L, 1UL, 2U);
    mutate(p+146L, 2UL, 2U);
    check(polygon_result(1), "exact synthetic SORTNORM diagram");
    mutate(p+74L, 9UL, 2U);
    check(polygon_result(0), "front branch invalid, no metadata returned");
    mutate(p+74L, 2UL, 2U);
    mutate(p+112L, 9UL, 2U);
    check(polygon_result(0), "back branch invalid");
    mutate(p+112L, 3UL, 2U);
    mutate(p+72L, 9UL, 2U);
    check(polygon_result(0), "continuation invalid");
    mutate(p+72L, 0UL, 2U);
    mutate(p+68L, 0UL, 2U);
    check(polygon_result(0), "zero relative target");
    mutate(p+68L, 2UL, 2U);
    check(polygon_result(0), "call overlaps SORTNORM operands");
    mutate(p+68L, 145UL, 2U);
    check(polygon_result(0), "target at final byte");
    mutate(p+68L, 65535UL, 2U);
    check(polygon_result(0), "target well beyond payload");
    mutate(p+68L, 72UL, 2U);
    check(polygon_result(1), "shared call deduplicated, unreachable bytes ignored");
    mutate(p+68L, 34UL, 2U);
    mutate(p+140L, 1UL, 2U);
    check(polygon_result(0), "local polygon texture index beyond list");
    mutate(p+140L, 0UL, 2U);
    mutate(p+146L, 1000UL, 2U);
    check(polygon_result(0), "point index outside physical table");
    mutate(p+146L, 999UL, 2U);
    check(polygon_result(0), "in-range but undefined polygon point");
    mutate(p+146L, 2UL, 2U);
    mutate(p+2L, 0UL, 2U);
    check(polygon_result(0), "zero point definition rejected");
    mutate(p+2L, 1001UL, 2U);
    check(polygon_result(0), "point definition count outside table");
    mutate(p+2L, 3UL, 2U);
    mutate(desc+12L, 74UL, 4U);
    check(polygon_result(0), "separate root must not borrow caller points");
    mutate(desc+12L, 110UL, 4U);
    check(polygon_result(1), "independent EOF entry differs from byte zero");
    mutate(desc+12L, 75UL, 4U);
    check(polygon_result(0), "declared root overlaps instruction");
    mutate(desc+12L, 185UL, 4U);
    check(polygon_result(0), "declared root lacks opcode word");
    mutate(desc+12L, 0xffffffffUL, 4U);
    check(polygon_result(0), "negative declared root rejected");
    mutate(desc+12L, 0UL, 4U);
    mutate(desc+16L, 0xffffffffUL, 4U);
    check(polygon_result(1), "unused descriptor root ignored");

    /* DEFP_START and even/odd polygon index padding. */
    check(polygon_payload(18UL, 1U, 0U), "truncated DEFP_START fixture");
    mutate(p, 7UL, 2U);
    mutate(p+2L, 1UL, 2U);
    check(polygon_result(0), "truncated point vector");
    check(polygon_payload(22UL, 1U, 0U), "last point definition fixture");
    mutate(p, 7UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+4L, 999UL, 2U);
    mutate(p+6L, 65535UL, 2U);
    check(polygon_result(1), "last physical point and ignored definition pad");
    mutate(p+4L, 1000UL, 2U);
    check(polygon_result(0), "first point beyond capacity");
    mutate(p+4L, 999UL, 2U);
    mutate(p+2L, 2UL, 2U);
    check(polygon_result(0), "point definition crosses capacity");
    check(polygon_payload(12006UL, 1U, 0U), "maximum point definition fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1000UL, 2U);
    check(polygon_result(1), "all 1000 physical points");
    check(polygon_payload(106UL, 1U, 1U), "even textured polygon fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 3UL, 2U);
    mutate(p+18L, 4UL, 2U);
    mutate(p+54L, 65535UL, 2U);
    check(polygon_result(1), "four vertices with ignored index pad and UVLs");
    mutate(p+18L, 2UL, 2U);
    check(polygon_result(0), "fewer than three vertices");
    check(polygon_payload(98UL, 1U, 0U), "25-flat-vertex fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 2UL, 2U);
    mutate(p+18L, 25UL, 2U);
    check(polygon_result(1), "25 physical vertex pointers");
    mutate(p+18L, 26UL, 2U);
    check(polygon_result(0), "26 exceeds physical vertex pointers");

    /* SUBCALL wrapper, rod texture, GLOW extent, EOF/gap behavior. */
    check(polygon_payload(58UL, 2U, 0U), "SUBCALL wrapper fixture");
    mutate(p, 6UL, 2U);
    mutate(p+2L, 9UL, 2U);
    mutate(p+16L, 22UL, 2U);
    mutate(p+22L, 4UL, 2U);
    mutate(p+50L, 34UL, 2U);
    mutate(p+52L, 34UL, 2U);
    mutate(desc+16L, 56UL, 4U);
    check(polygon_result(1), "wrapper before separate root, angle physical boundary");
    mutate(p+2L, 10UL, 2U);
    check(polygon_result(0), "SUBCALL angle outside array");
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 0UL, 2U);
    check(polygon_result(0), "SUBCALL zero offset");
    check(polygon_payload(38UL, 1U, 1U), "rod fixture");
    mutate(p, 5UL, 2U);
    check(polygon_result(1), "rod texture zero");
    mutate(p+2L, 1UL, 2U);
    check(polygon_result(0), "rod texture outside local list");
    check(polygon_payload(6UL, 1U, 0U), "GLOW fixture");
    mutate(p, 8UL, 2U);
    mutate(p+2L, 65535UL, 2U);
    check(polygon_result(1), "unused unsigned GLOW operand may return at EOF");
    check(polygon_payload(4UL, 1U, 0U), "GLOW missing continuation fixture");
    mutate(p, 8UL, 2U);
    check(polygon_result(0), "non-EOF missing continuation");
    check(polygon_payload(1UL, 1U, 0U), "one-byte model fixture");
    check(polygon_result(0), "truncated EOF opcode");
    check(polygon_payload(6UL, 1U, 0U), "gapped stream fixture");
    mutate(p+2L, 65535UL, 2U);
    check(polygon_result(1), "unreachable gap ignored");
    mutate(desc+12L, 3UL, 4U);
    for (i = 0U; i < 3U; ++i) mutate(p+3L+i, 0UL, 1U);
    check(polygon_result(1), "odd separate entry with nonoverlapping EOF");

    check(polygon_frontier(1), "128-pending boundary fixture");
    check(polygon_result(1), "pending capacity inclusive with dedup");
    check(polygon_frontier(0), "129-pending boundary fixture");
    check(polygon_result(0), "pending capacity fail closed");
    check(polygon_work_budget(65535UL), "65536-command boundary fixture");
    check(polygon_result(1), "65536 distinct commands accepted");
    check(polygon_work_budget(65536UL), "65537-command boundary fixture");
    check(polygon_result(0), "command budget fail closed");
    check(build(), "restore fixture after polygon commands");
}

/* Four sibling groups keep the entry-table boundary isolated from
   runtime depth, work and the pending frontier. Empty summaries. */
static int definition_entries(unsigned int entries)
{
    FILE *f;
    unsigned int i, j, n, leaves = entries-5U;
    long group = 82L, pc, child;
    int ok = polygon_payload(90UL+22UL*leaves, 1U, 0U);
    if (!ok) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    for (i = 0U; ok && i < 4U; ++i) {
        n = leaves/4U + (i < leaves%4U ? 1U : 0U);
        ok = put(f, 62488L+20L*i, 6UL, 2U) &&
            put(f, 62488L+20L*i+16L, (unsigned long)(group-20L*i), 2U);
        for (j = 0U; ok && j < n; ++j) {
            pc = group+20L*j;
            child = group+20L*n+2L+2L*j;
            ok = put(f, 62488L+pc, 6UL, 2U) &&
                put(f, 62488L+pc+16L, (unsigned long)(child-pc), 2U);
        }
        group += 22L*n+2L;
    }
    return fclose(f) == 0 && ok;
}

/* All nonempty children remain live until the lower-address caller
   is summarized. Identical sets at distinct entries need not alias. */
static int definition_live(unsigned int children)
{
    FILE *f;
    unsigned int i;
    long child, pc;
    int ok = polygon_payload(38UL*children+2UL, 1U, 0U);
    if (!ok) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    for (i = 0U; ok && i < children; ++i) {
        pc = 20L*i;
        child = 20L*children+2L+18L*i;
        ok = put(f, 62488L+pc, 6UL, 2U) &&
            put(f, 62488L+pc+16L, (unsigned long)(child-pc), 2U) &&
            put(f, 62488L+child, 1UL, 2U) &&
            put(f, 62488L+child+2L, 1UL, 2U);
    }
    return fclose(f) == 0 && ok;
}

static void point_definitions(void)
{
    const long p = 62488L, desc = 61754L;
    /* Two SORT children define disjoint sets; after both return,
       their union satisfies the continuation. */
    check(polygon_payload(122UL, 1U, 0U), "sort definition union fixture");
    mutate(p, 4UL, 2U);
    mutate(p+28L, 70UL, 2U);
    mutate(p+30L, 88UL, 2U);
    mutate(p+32L, 2UL, 2U);
    mutate(p+34L, 3UL, 2U);
    mutate(p+64L, 1UL, 2U);
    mutate(p+66L, 2UL, 2U);
    mutate(p+70L, 1UL, 2U);
    mutate(p+72L, 1UL, 2U);
    mutate(p+88L, 7UL, 2U);
    mutate(p+90L, 2UL, 2U);
    mutate(p+92L, 1UL, 2U);
    check(polygon_result(1), "both SORT children define points for continuation");
    mutate(p+92L, 2UL, 2U);
    check(polygon_result(0), "hole in union is not defined");
    mutate(p+92L, 1UL, 2U);
    mutate(p+28L, 88UL, 2U);
    mutate(p+30L, 70UL, 2U);
    check(polygon_result(1), "swapped branches same union");
    mutate(desc+12L, 32UL, 4U);
    check(polygon_result(0), "declared continuation entry requires incoming points");
    mutate(desc+12L, 70UL, 4U);
    check(polygon_result(1), "independent defining child is valid");

    /* Figure: one branch defines all three points; the other uses
       them. Both orders require them before SORT. */
    check(polygon_payload(158UL, 1U, 0U), "sort both orders fixture");
    mutate(p, 7UL, 2U);
    mutate(p+2L, 3UL, 2U);
    mutate(p+44L, 4UL, 2U);
    mutate(p+72L, 34UL, 2U);
    mutate(p+74L, 76UL, 2U);
    mutate(p+78L, 1UL, 2U);
    mutate(p+80L, 3UL, 2U);
    mutate(p+120L, 2UL, 2U);
    mutate(p+122L, 3UL, 2U);
    mutate(p+152L, 1UL, 2U);
    mutate(p+154L, 2UL, 2U);
    check(polygon_result(1), "prefix satisfies both sort orders");
    mutate(p+4L, 1UL, 2U);
    check(polygon_result(0), "definition in one branch cannot satisfy other in both orders");
    mutate(p+72L, 76UL, 2U);
    mutate(p+74L, 34UL, 2U);
    check(polygon_result(0), "reversing encoded sort targets does not hide missing point");
    mutate(p+4L, 0UL, 2U);
    check(polygon_result(1), "restored prefix with reversed targets");

    /* SUBCALL shares the transformed point table; child output
       is available in the continuation. */
    check(polygon_payload(100UL, 1U, 0U), "subcall definition fixture");
    mutate(p, 6UL, 2U);
    mutate(p+16L, 58UL, 2U);
    mutate(p+20L, 2UL, 2U);
    mutate(p+22L, 3UL, 2U);
    mutate(p+52L, 1UL, 2U);
    mutate(p+54L, 2UL, 2U);
    mutate(p+58L, 1UL, 2U);
    mutate(p+60L, 3UL, 2U);
    check(polygon_result(1), "subcall definitions flow into continuation");
    mutate(p+54L, 3UL, 2U);
    check(polygon_result(0), "child does not define every continuation index");

    /* Both calls target the continuation itself (three uses). */
    check(polygon_payload(50UL, 1U, 0U), "shared continuation fixture");
    mutate(p, 4UL, 2U);
    mutate(p+28L, 32UL, 2U);
    mutate(p+30L, 32UL, 2U);
    mutate(p+32L, 1UL, 2U);
    mutate(p+34L, 1UL, 2U);
    check(polygon_result(1), "same entry used by two calls and continuation");

    /* Last bit and cross-byte boundaries in both summary sets. */
    check(polygon_payload(82UL, 1U, 0U), "point bit boundaries fixture");
    mutate(p, 7UL, 2U);
    mutate(p+2L, 3UL, 2U);
    mutate(p+4L, 997UL, 2U);
    mutate(p+44L, 2UL, 2U);
    mutate(p+46L, 3UL, 2U);
    mutate(p+74L, 997UL, 2U);
    mutate(p+76L, 998UL, 2U);
    mutate(p+78L, 999UL, 2U);
    check(polygon_result(1), "high physical point bits defined");
    mutate(p+74L, 996UL, 2U);
    check(polygon_result(0), "neighboring high bit not defined");
    mutate(p+4L, 7UL, 2U);
    mutate(p+74L, 7UL, 2U);
    mutate(p+76L, 8UL, 2U);
    mutate(p+78L, 9UL, 2U);
    check(polygon_result(1), "definition crosses bitset byte");
    mutate(p+74L, 6UL, 2U);
    check(polygon_result(0), "preceding bit remains unset");

    check(polygon_payload(54UL, 1U, 0U), "use before definition fixture");
    mutate(p, 2UL, 2U);
    mutate(p+2L, 3UL, 2U);
    mutate(p+36L, 1UL, 2U);
    mutate(p+38L, 1UL, 2U);
    check(polygon_result(0), "later definition cannot undo earlier missing read");

    check(definition_entries(256U), "256-entry policy fixture");
    check(polygon_result(1), "256 entries with empty summaries accepted");
    check(definition_entries(257U), "257-entry policy fixture");
    check(polygon_result(0), "entry table capacity fail closed");
    check(definition_live(32U), "32-live summary fixture");
    check(polygon_result(1), "32 nonempty live summaries accepted");
    check(definition_live(33U), "33-live summary fixture");
    check(polygon_result(0), "summary pool capacity fail closed");
    check(build(), "restore fixture after definition flow");
}

/* A chain of instance-producing calls. With prefix=2 the byte-zero
   entry returns immediately and only the descriptor reaches the chain. */
static int runtime_subchain(unsigned int depth, unsigned int prefix,
    unsigned int separate)
{
    FILE *f;
    unsigned int i;
    long at;
    int ok = polygon_payload(prefix+22UL*depth+2UL, 1U, 0U);
    if (!ok) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    ok = put(f, 61754L+12L, separate, 4U);
    for (i = 0U; ok && i < depth; ++i) {
        at = 62488L+prefix+22L*i;
        ok = put(f, at, 6UL, 2U) && put(f, at+16L, 22UL, 2U);
    }
    return fclose(f) == 0 && ok;
}

/* Each sort calls the next level and an independent EOF. Unlike a
   doubled child, the execution cost is linear. A prefix optionally
   tests tail composition into a separately declared entry. */
static int runtime_sortchain(unsigned int depth, unsigned int prefix)
{
    FILE *f;
    unsigned int i;
    long at;
    int ok = polygon_payload(prefix+36UL*depth+2UL, 1U, 0U);
    if (!ok) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    if (prefix)
        ok = put(f, 62488L, 8UL, 2U) &&
            put(f, 61754L+12L, prefix, 4U);
    for (i = 0U; ok && i < depth; ++i) {
        at = 62488L+prefix+36L*i;
        ok = put(f, at, 4UL, 2U) &&
            put(f, at+28L, 36UL, 2U) && put(f, at+30L, 34UL, 2U);
    }
    return fclose(f) == 0 && ok;
}

/* C(0)=2 (GLOW, EOF), C(k)=2+2*C(k-1).
   Fourteen doubled calls give 65534 executed commands. Add
   two or three GLOWs to the outer continuation for exact limits. */
static int runtime_expanded(unsigned int pad)
{
    FILE *f;
    unsigned int i, delta;
    long at = 62488L;
    int ok = polygon_payload(14UL*34UL+4UL*pad+6UL, 1U, 0U);
    if (!ok) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    for (i = 0U; ok && i < pad; ++i)
        ok = put(f, at+32L+4L*i, 8UL, 2U);
    for (i = 0U; ok && i < 14U; ++i) {
        delta = 34U+(i == 0U ? 4U*pad : 0U);
        ok = put(f, at, 4UL, 2U) &&
            put(f, at+28L, delta, 2U) && put(f, at+30L, delta, 2U);
        at += delta;
    }
    if (ok) ok = put(f, at, 8UL, 2U);
    return fclose(f) == 0 && ok;
}

static void polygon_execution(void)
{
    const long p = 62488L, desc = 61754L;
    check(runtime_subchain(3U, 0U, 0U), "three nested instance calls");
    check(polygon_result(1), "same whole and separate root: two caller contexts plus three");
    check(runtime_subchain(4U, 0U, 22U), "whole four / separate three fixture");
    check(polygon_result(1), "whole and separate contexts exactly fill physical stack");
    mutate(desc+12L, 0UL, 4U);
    check(polygon_result(0), "separate root alias zero has stricter stack budget");
    check(runtime_subchain(5U, 0U, 44U), "whole five / separate three fixture");
    check(polygon_result(0), "whole root exceeds instance stack");
    check(runtime_subchain(3U, 2U, 2U), "independent separate root three fixture");
    check(polygon_result(1), "independent separate root exactly fills stack");
    check(runtime_subchain(4U, 2U, 2U), "independent separate root four fixture");
    check(polygon_result(0), "separate-only root exceeds instance stack");

    /* Siblings release instances; only the peak is counted. */
    check(polygon_payload(88UL, 1U, 0U), "returning sibling instances fixture");
    mutate(p, 6UL, 2U);
    mutate(p+16L, 42UL, 2U);
    mutate(p+20L, 6UL, 2U);
    mutate(p+36L, 22UL, 2U);
    mutate(p+42L, 6UL, 2U);
    mutate(p+58L, 22UL, 2U);
    mutate(p+64L, 6UL, 2U);
    mutate(p+80L, 22UL, 2U);
    check(polygon_result(1), "sequential depth-three calls do not accumulate instances");

    check(runtime_sortchain(64U, 0U), "64 nested SORT calls fixture");
    check(polygon_result(1), "64 nested SORTs use no instance slots");
    check(runtime_sortchain(65U, 0U), "65 nested SORT calls fixture");
    check(polygon_result(0), "interpreter nesting policy fails closed");
    check(runtime_sortchain(64U, 4U), "tail entry with 64 nested SORT calls");
    check(polygon_result(1), "tail continuation adds no nested call");
    check(runtime_expanded(2U), "65536 expanded commands fixture");
    check(polygon_result(1), "65536 expanded commands with shared child accepted");
    check(runtime_expanded(3U), "65537 expanded commands fixture");
    check(polygon_result(0), "65537 expanded commands rejected despite small graph");
    check(build(), "restore fixture after polygon execution");
}

/* Point zero is defined by the caller; polygon vertices all use it. */
static void glow_tmap(long at)
{
    mutate(at, 3UL, 2U);
    mutate(at+2L, 3UL, 2U);
}

static void polygon_glow(void)
{
    const long p = 62488L, desc = 61754L;

    /* Direct scalar read: all nonzero unsigned words are invalid
       when consumed, including 0xffff (not the dword -1 sentinel). */
    check(polygon_payload(94UL, 1U, 1U), "glow direct read fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 8UL, 2U);
    glow_tmap(p+20L);
    check(polygon_result(1), "scalar glow index zero");
    mutate(p+18L, 1UL, 2U);
    check(polygon_result(0), "scalar glow index one outside array");
    mutate(p+18L, 32768UL, 2U);
    check(polygon_result(0), "glow operand zero-extends high bit");
    mutate(p+18L, 65535UL, 2U);
    check(polygon_result(0), "0xffff glow is not sentinel");

    check(polygon_payload(98UL, 1U, 1U), "glow overwrite fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 8UL, 2U);
    mutate(p+18L, 65535UL, 2U);
    mutate(p+20L, 8UL, 2U);
    glow_tmap(p+24L);
    check(polygon_result(1), "unconsumed bad glow overwritten before textured read");
    mutate(p+22L, 1UL, 2U);
    check(polygon_result(0), "invalid replacement consumed");
    /* Changing the earlier GLOW to a read is tested below; a later
       overwrite cannot repair any error on a facing path. */

    check(polygon_payload(166UL, 1U, 1U), "nonconsuming polygons fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 8UL, 2U);
    mutate(p+18L, 1UL, 2U);
    mutate(p+20L, 2UL, 2U);
    mutate(p+22L, 3UL, 2U);
    mutate(p+56L, 5UL, 2U);
    check(polygon_result(1), "FLATPOLY and RODBM do not consume glow");
    glow_tmap(p+92L);
    check(polygon_result(0), "pending glow survives flat polygon and rod");

    /* An invalid read must remain an error even if a subsequent
       instruction replaces the index with zero. */
    check(polygon_payload(98UL, 1U, 1U), "read then overwrite fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 8UL, 2U);
    mutate(p+18L, 1UL, 2U);
    glow_tmap(p+20L);
    mutate(p+92L, 8UL, 2U);
    check(polygon_result(0), "later good operand cannot erase bad read");

    /* A child with empty point summary still changes global glow. */
    check(polygon_payload(116UL, 1U, 1U), "subcall sets pending glow fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 6UL, 2U);
    mutate(p+32L, 94UL, 2U);
    glow_tmap(p+36L);
    mutate(p+110L, 8UL, 2U);
    mutate(p+112L, 1UL, 2U);
    check(polygon_result(0), "child pending glow flows back to caller");
    mutate(p+112L, 0UL, 2U);
    check(polygon_result(1), "child sets valid glow");
    mutate(p+112L, 65535UL, 2U);
    mutate(p+36L, 0UL, 2U);
    check(polygon_result(1), "bad child glow unused at caller EOF");

    check(polygon_payload(116UL, 1U, 1U), "subcall consumes caller glow fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 8UL, 2U);
    mutate(p+18L, 1UL, 2U);
    mutate(p+20L, 6UL, 2U);
    mutate(p+36L, 22UL, 2U);
    glow_tmap(p+42L);
    check(polygon_result(0), "child reads bad caller glow");
    mutate(p+18L, 0UL, 2U);
    check(polygon_result(1), "valid glow shared with child");

    /* The figure: A sets bad glow, B may consume it or be culled.
       B before A is safe by itself; A before B is potentially unsafe. */
    check(polygon_payload(130UL, 1U, 1U), "sort orders glow fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 4UL, 2U);
    mutate(p+44L, 34UL, 2U);
    mutate(p+46L, 40UL, 2U);
    mutate(p+50L, 8UL, 2U);
    mutate(p+52L, 1UL, 2U);
    glow_tmap(p+56L);
    check(polygon_result(0), "one possible SORT order reads a bad index");
    mutate(p+44L, 40UL, 2U);
    mutate(p+46L, 34UL, 2U);
    check(polygon_result(0), "swapping sort fields cannot hide an unsafe order");
    mutate(p+52L, 0UL, 2U);
    check(polygon_result(1), "valid index in both sort orders");

    /* Same child is executed twice: first draw can have no pending
       glow, but first return sets bad glow for the second draw. */
    check(polygon_payload(128UL, 1U, 1U), "repeated glow child fixture");
    mutate(p, 1UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+16L, 4UL, 2U);
    mutate(p+44L, 34UL, 2U);
    mutate(p+46L, 34UL, 2U);
    glow_tmap(p+50L);
    mutate(p+122L, 8UL, 2U);
    mutate(p+124L, 1UL, 2U);
    check(polygon_result(0), "shared child second execution consumes first exit state");
    mutate(p+46L, 32UL, 2U);
    check(polygon_result(1), "one child call leaves bad glow unused");
    mutate(p+46L, 34UL, 2U);
    mutate(p+124L, 0UL, 2U);
    check(polygon_result(1), "valid glow in both repeated executions");

    /* Separate root calls start off, while fallthrough into the
       very same entry must use the caller's pending state. */
    check(polygon_payload(94UL, 1U, 1U), "tail entry glow fixture");
    mutate(p, 8UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+4L, 1UL, 2U);
    mutate(p+6L, 1UL, 2U);
    glow_tmap(p+20L);
    mutate(desc+12L, 4UL, 4U);
    check(polygon_result(0), "tail continuation into declared root preserves bad glow");
    mutate(p+2L, 0UL, 2U);
    check(polygon_result(1), "tail continuation with zero index");

    check(polygon_payload(96UL, 1U, 1U), "separate invocation resets glow fixture");
    mutate(p, 8UL, 2U);
    mutate(p+2L, 65535UL, 2U);
    mutate(p+6L, 1UL, 2U);
    mutate(p+8L, 1UL, 2U);
    glow_tmap(p+22L);
    mutate(desc+12L, 6UL, 4U);
    check(polygon_result(1), "new independent draw discards previous pending glow");
    check(build(), "restore fixture after glow checks");
}

static void morph_candidate(void)
{
    const long p = 62488L, desc = 61754L, first = 38444L;
    /* A robot may be selected even when the gun count is zero. */
    check(polygon_payload(4UL, 1U, 0U), "normal EOF candidate boundary");
    check(polygon_result(1), "normal EOF model is not subject to morph");
    mutate(first, 1UL, 4U);
    check(polygon_result(1), "unused robot record is ignored");
    mutate(38440L, 1UL, 4U);
    check(polygon_result(0), "zero-gun model beyond declared count");
    mutate(first, 85UL, 4U);
    check(polygon_result(0), "zero-gun model beyond physical count");
    mutate(first, 0xffffffffUL, 4U);
    check(polygon_result(0), "zero-gun negative model");
    mutate(first, 0UL, 4U);
    mutate(desc+452L, 255UL, 1U);
    check(polygon_result(0), "morph root cannot begin at EOF");

    check(polygon_payload(26UL, 1U, 0U), "one point source fixture");
    mutate(38440L, 1UL, 4U);
    mutate(desc+452L, 255UL, 1U);
    mutate(p, 7UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+4L, 199UL, 2U);
    check(polygon_result(1), "physical exclusive end 200 is safe");
    mutate(p+4L, 200UL, 2U);
    check(polygon_result(0), "morph source begins beyond capacity");
    mutate(38440L, 0UL, 4U);
    check(polygon_result(1), "normal destination 200 is valid");
    mutate(p+4L, 999UL, 2U);
    check(polygon_result(1), "normal destination 999 is valid");

    check(polygon_payload(44UL, 2U, 0U), "adjacent source slices");
    mutate(38440L, 1UL, 4U);
    mutate(desc+452L, 255UL, 1U);
    mutate(desc+16L, 22UL, 4U);
    mutate(p, 7UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+22L, 7UL, 2U);
    mutate(p+24L, 1UL, 2U);
    mutate(p+26L, 1UL, 2U);
    check(polygon_result(1), "adjacent root ranges and rooted tree");
    mutate(p+26L, 0UL, 2U);
    check(polygon_result(0), "two live roots overlap");
    mutate(p+26L, 1UL, 2U);
    mutate(desc+16L, 0UL, 4U);
    check(polygon_result(0), "aliased root overlaps itself");
    mutate(desc+16L, 22UL, 4U);
    mutate(desc+452L, 1UL, 1U);
    check(polygon_result(0), "root appears as child of another node");
    mutate(desc+452L, 255UL, 1U);
    mutate(desc+453L, 255UL, 1U);
    check(polygon_result(0), "orphan child");
    mutate(desc+453L, 0UL, 1U);
    check(polygon_result(1), "restored root tree");

    /* A later definition may write different rotated destination
       slots but must read from the initialized entry prefix. */
    check(polygon_payload(54UL, 1U, 0U), "later alternate definition fixture");
    mutate(38440L, 1UL, 4U);
    mutate(desc+452L, 255UL, 1U);
    mutate(p, 7UL, 2U);
    mutate(p+2L, 1UL, 2U);
    mutate(p+4L, 199UL, 2U);
    mutate(p+20L, 7UL, 2U);
    mutate(p+22L, 1UL, 2U);
    mutate(p+24L, 999UL, 2U);
    check(polygon_result(1), "alternate source count fits despite high destination");
    mutate(p+22L, 2UL, 2U);
    mutate(p+24L, 998UL, 2U);
    check(polygon_result(0), "later definition exceeds initialized source prefix");
    mutate(p+4L, 10UL, 2U);
    check(polygon_result(0), "uninitialized source even inside physical table");

    /* Extra U/V fetch at fan end is not validated as stored data. */
    check(polygon_payload(142UL, 1U, 1U), "textured morph fan fixture");
    mutate(38440L, 1UL, 4U);
    mutate(desc+452L, 255UL, 1U);
    mutate(p, 1UL, 2U);
    mutate(p+2L, 4UL, 2U);
    mutate(p+52L, 3UL, 2U);
    mutate(p+54L, 4UL, 2U);
    check(polygon_result(1), "quad fan with only EOF after UVLs accepted");
    check(build(), "restore normal fixture after morph checks");
}

/* Independent normal-only descriptors with EOF streams, no robots.
   A chain with N nodes has N-1 nonzero links. */
static int lod_fixture(unsigned int n)
{
    FILE *f;
    unsigned int i;
    long desc, d = 61754L + 738L*n + 6640L;
    int ok;
    if (!build()) return 0;
    f = fopen(fixture, "r+b");
    if (!f) return 0;
    ok = put(f, 0L, (unsigned long)d, 4U) &&
        put(f, 61750L, n, 4U) &&
        put(f, d, 0UL, 4U) && put(f, d+4L, 0UL, 4U);
    for (i = 0U; ok && i < n; ++i) {
        desc = 61754L + 734L*i;
        ok = put(f, desc, 1UL, 4U) && put(f, desc+4L, 4UL, 4U) &&
            put(f, desc+726L, 65536UL, 4U) &&
            put(f, desc+733L, i+1U < n ? i+2U : 0U, 1U);
    }
    return fclose(f) == 0 && ok;
}

static void lod_bounds(void)
{
    const long r0 = 61754L+726L, r1 = r0+734L, r2 = r1+734L;
    const long l0 = r0+7L, l1 = r1+7L, l2 = r2+7L;
    const long r83 = r0+83L*734L, l84 = l0+84L*734L;
    check(lod_fixture(1U), "one terminal model");
    mutate(r0, 0xffffffffUL, 4U);
    check(polygon_result(1), "unconsumed terminal radius ignored");
    mutate(l0, 1UL, 1U);
    check(polygon_result(0), "one-based self cycle");
    mutate(l0, 2UL, 1U);
    check(polygon_result(0), "link beyond declared count");
    mutate(l0, 255UL, 1U);
    check(polygon_result(0), "link beyond physical capacity");
    check(lod_fixture(3U), "three-model LOD chain");
    check(polygon_result(1), "ordinary finite chain");
    mutate(r0, 42949672UL, 4U);
    mutate(r1, 21474836UL, 4U);
    check(polygon_result(1), "stage one and two exact floor boundaries");
    mutate(r0, 42949673UL, 4U);
    check(polygon_result(0), "stage one threshold overflow");
    mutate(r0, 1UL, 4U);
    mutate(r1, 21474837UL, 4U);
    check(polygon_result(0), "stage two overflow despite valid stage one");
    mutate(l0, 0UL, 1U);
    check(polygon_result(1), "direct start at second model resets stage");
    mutate(l0, 2UL, 1U);
    mutate(r1, 0x80000000UL, 4U);
    check(polygon_result(0), "negative linked radius");
    mutate(r1, 0xffffffffUL, 4U);
    check(polygon_result(0), "minus one linked radius");
    mutate(r1, 0UL, 4U);
    check(polygon_result(1), "zero threshold still has bounded chain");
    mutate(r2, 0x80000000UL, 4U);
    check(polygon_result(1), "negative unconsumed target radius");
    mutate(l1, 1UL, 1U);
    check(polygon_result(0), "two-model loop");
    mutate(l1, 3UL, 1U);
    mutate(l2, 1UL, 1U);
    mutate(r2, 0UL, 4U);
    check(polygon_result(0), "three-model loop even with zero radius");
    mutate(l0, 0UL, 1U);
    mutate(l1, 1UL, 1U);
    mutate(l2, 2UL, 1U);
    check(polygon_result(1), "backward IDs form a valid acyclic chain");
    mutate(r1, 21474837UL, 4U);
    check(polygon_result(0), "backward chain stage two overflow");
    mutate(r1, 1UL, 4U);
    mutate(l2, 1UL, 1U);
    check(polygon_result(1), "two starts share terminal target");
    mutate(l0, 2UL, 1U);
    check(polygon_result(0), "cycle reached from another start");
    mutate(l0, 0UL, 1U);
    mutate(r0+4L, 50UL, 1U);
    check(polygon_result(1), "normal target may use more textures than source");

    check(lod_fixture(85U), "maximum number of declared models");
    mutate(r83, 511305UL, 4U);
    check(polygon_result(1), "stage 84 floor boundary and target ID 84");
    mutate(r83, 511306UL, 4U);
    check(polygon_result(0), "stage 84 threshold overflow");
    mutate(r83, 0UL, 4U);
    check(polygon_result(1), "stage 84 zero radius");
    mutate(l84, 1UL, 1U);
    check(polygon_result(0), "85-model cycle");
    mutate(l84, 86UL, 1U);
    check(polygon_result(0), "target ID 85 beyond physical limit");
    check(build(), "restore fixture after LOD tests");
}

static void override_metadata(void)
{
    DmsD1PigMetadata m;
    const long t0 = 61754L+730L, t1 = t0+734L, t2 = t1+734L;
    const unsigned int both = DMS_D1_OVERRIDE_PARTS | DMS_D1_OVERRIDE_WHOLE;
    check(lod_fixture(3U), "three-model override summary fixture");
    check(dms_d1_pig_metadata(fixture, &m) &&
          m.model_override_modes[0] == both && m.model_override_modes[1] == both &&
          m.model_override_modes[2] == both && m.model_override_modes[3] == 0U &&
          m.model_override_modes[84] == 0U, "empty lists and unused summary slots");
    mutate(t2, 1UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m) &&
          m.model_override_modes[0] == DMS_D1_OVERRIDE_PARTS &&
          m.model_override_modes[1] == DMS_D1_OVERRIDE_PARTS &&
          m.model_override_modes[2] == both, "transitive growth not global resource error");
    mutate(t0, 10UL, 1U); mutate(t1, 10UL, 1U); mutate(t2, 9UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m) &&
          m.model_override_modes[0] == both && m.model_override_modes[1] == both &&
          m.model_override_modes[2] == both, "exact capacity and decreasing list");
    mutate(t1, 11UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m) &&
          m.model_override_modes[0] == DMS_D1_OVERRIDE_PARTS &&
          m.model_override_modes[1] == 0U && m.model_override_modes[2] == both,
          "eleven invalid for override only");
    mutate(t0+3L, 0UL, 1U); mutate(t1+3L, 1UL, 1U); mutate(t2+3L, 2UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m) &&
          m.model_override_modes[0] == both && m.model_override_modes[1] == 0U &&
          m.model_override_modes[2] == DMS_D1_OVERRIDE_PARTS,
          "backward chain uses original starting count");
    mutate(t0+3L, 3UL, 1U);
    memset(&m, 255, sizeof(m));
    check(!dms_d1_pig_metadata(fixture, &m) && m.model_override_modes[0] == 0U &&
          m.model_override_modes[84] == 0U, "cyclic chain clears derived summary");
    check(build(), "restore after override metadata checks");
}

static void inner_model_metadata(void)
{
    DmsD1PigMetadata m, zero;
    const long start = 57832L;
    check(build(), "inner model metadata fixture");
    mutate(57828L, 5UL, 4U);
    mutate(start + 2L, 0UL, 1U);
    mutate(start + 115L + 2L, 127UL, 1U);
    mutate(start + 230L + 2L, 128UL, 1U);
    mutate(start + 345L + 2L, 254UL, 1U);
    mutate(start + 460L + 2L, 255UL, 1U);
    mutate(start + 575L + 2L, 99UL, 1U);
    mutate(start + 29L*115L + 2L, 127UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m) && m.weapons == 5U &&
          m.weapon_inner_model[0] == 0U && m.weapon_inner_model[1] == 127U &&
          m.weapon_inner_model[2] == 128U && m.weapon_inner_model[3] == 254U &&
          m.weapon_inner_model[4] == 255U && m.weapon_inner_model[5] == 0U &&
          m.weapon_inner_model[29] == 0U,
          "raw inner bytes retained; unused weapon slots ignored");
    mutate(start + 1L*115L, 2UL, 1U);
    check(dms_d1_pig_metadata(fixture, &m) && m.weapon_inner_model[1] == 127U,
          "actual saved draw gate, not nominal weapon render type");
    mutate(57828L, 31UL, 4U);
    memset(&m, 255, sizeof(m)); memset(&zero, 0, sizeof(zero));
    check(!dms_d1_pig_metadata(fixture, &m) &&
          memcmp(&m, &zero, sizeof(m)) == 0, "failed metadata clears inner bytes");
    check(build(), "restore after inner model checks");
}

static void replacement_bounds(void)
{
    DmsD1PigMetadata m, zero;
    const long dying = 61754L + 738L*3L + 160L, dead = dying + 340L;
    long table;
    unsigned int i;
    check(lod_fixture(3U), "three-model replacement fixture");
    memset(&zero, 0, sizeof(zero));
    for (i = 0U; i < 2U; ++i) {
        table = i ? dead : dying;
        mutate(table, 0xffffffffUL, 4U);
        mutate(table + 4L, 2UL, 4U);
        check(dms_d1_pig_metadata(fixture, &m), "absent and last declared replacements");
        check((i ? m.model_dead[0] : m.model_dying[0]) == 0U &&
              (i ? m.model_dead[1] : m.model_dying[1]) == 3U,
              "replacement encoding: zero absent, target+1 present");
        mutate(table, 0UL, 4U);
        check(dms_d1_pig_metadata(fixture, &m), "zero and self replacement");
        check((i ? m.model_dead[0] : m.model_dying[0]) == 1U, "target zero encoded one");
        mutate(table + 8L, 1UL, 4U);
        check(dms_d1_pig_metadata(fixture, &m), "replacement cycle is not a traversal");
        mutate(table + 8L, 3UL, 4U);
        memset(&m, 255, sizeof(m));
        check(!dms_d1_pig_metadata(fixture, &m) &&
            memcmp(&m, &zero, sizeof(m)) == 0, "undeclared target clears output");
        mutate(table + 8L, 85UL, 4U);
        check(!dms_d1_pig_metadata(fixture, &m), "outside physical table");
        mutate(table + 8L, 0xfffffffeUL, 4U);
        check(!dms_d1_pig_metadata(fixture, &m), "negative non-sentinel replacement");
        mutate(table + 8L, 0x80000000UL, 4U);
        check(!dms_d1_pig_metadata(fixture, &m), "minimum signed replacement");
        mutate(table + 8L, 0x7fffffffUL, 4U);
        check(!dms_d1_pig_metadata(fixture, &m), "maximum signed replacement");
        mutate(table + 8L, 0xffffffffUL, 4U);
        mutate(table + 12L, 0xfffffffeUL, 4U);
        mutate(table + 336L, 85UL, 4U);
        check(dms_d1_pig_metadata(fixture, &m), "undeclared source values do not reject metadata");
        check((i ? m.model_dead[3] : m.model_dying[3]) == (i ? 255U : 0U) &&
              (i ? m.model_dead[84] : m.model_dying[84]) == (i ? 255U : 0U),
              "unused dying skipped, unused dead classified");
    }
    check(lod_fixture(85U), "maximum replacement capacity");
    table = 61754L + 738L*85L + 160L;
    mutate(table + 336L, 84UL, 4U);
    mutate(table + 340L + 336L, 84UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m) &&
        m.model_dying[84] == 85U && m.model_dead[84] == 85U, "last physical source and target");
    mutate(table + 340L + 336L, 85UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "last dead source invalid target");
    check(lod_fixture(0U), "no declared replacement sources");
    table = 61754L + 160L;
    mutate(table, 0xfffffffeUL, 4U);
    mutate(table + 340L, 85UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m) &&
        m.model_dying[0] == 0U && m.model_dead[0] == 255U,
        "zero-model fixture still classifies physical Dead, ignores Dying");
    table += 340L;
    mutate(table, 0UL, 4U);
    mutate(table + 4L, 69UL, 4U);
    mutate(table + 8L, 70UL, 4U);
    mutate(table + 12L, 0xfffffffeUL, 4U);
    mutate(table + 16L, 0x7fffffffUL, 4U);
    mutate(table + 332L, 84UL, 4U);
    mutate(table + 336L, 0xffffffffUL, 4U);
    check(dms_d1_pig_metadata(fixture, &m) &&
        m.model_dead[0] == 1U && m.model_dead[1] == 70U &&
        m.model_dead[2] == 71U && m.model_dead[3] == 255U &&
        m.model_dead[4] == 255U && m.model_dead[83] == 85U &&
        m.model_dead[84] == 0U, "classify all physical Dead slots without polygon sources");
    check(build(), "restore after model replacement checks");
}

static void player_weapon_metadata(void)
{
    DmsD1PigMetadata m;
    DmsD1PlayerWeaponMetadata w, zero;
    const long row0 = 57832L, row29 = 57832L + 29L*115L;
    memset(&zero, 0, sizeof(zero));
    check(build(), "player cost table fixture");
    mutate(57828L, 21UL, 4U);
    mutate(row0+13L, 0xfeUL, 1U);
    mutate(row0+14L, 0xffUL, 1U);
    mutate(row0+23L, 0x80000001UL, 4U);
    mutate(row0+27L, 0x12345678UL, 4U);
    mutate(row29+13L, 127UL, 1U);
    mutate(row29+14L, 128UL, 1U);
    mutate(row29+23L, 0x7fffffffUL, 4U);
    check(dms_d1_pig_metadata_with_player_weapons(fixture,&m,&w), "bounded optional player cost table");
    check(m.weapons == 21U && w.row[0].count == 254U && w.row[0].ammo == 255U, "raw signed byte costs");
    check(w.row[0].energy[0] == 1U && w.row[0].energy[3] == 128U &&
        w.row[0].wait[0] == 0x78U && w.row[0].wait[3] == 0x12U, "raw little endian cost and wait");
    check(w.row[29].count == 127U && w.row[29].ammo == 128U &&
        w.row[29].energy[0] == 255U && w.row[29].energy[3] == 127U,
        "undeclared physical cost row is captured");
    mutate(57828L, 31UL, 4U);
    check(!dms_d1_pig_metadata_with_player_weapons(fixture,&m,&w) &&
        m.weapons == 0U && memcmp(&w,&zero,sizeof(w)) == 0, "invalid count resets optional output");
    check(build(), "restore fixture after player metadata");
}

static void projectile_metadata(void)
{
    DmsD1PigMetadata m;
    DmsD1ProjectileMetadata q, zero;
    const long row = 57832L + 20L*115L;
    memset(&zero,0,sizeof(zero));
    check(build(), "projectile rows fixture");
    mutate(57828L,21UL,4U);
    mutate(row,255UL,1U);
    mutate(row+4L,255UL,1U);
    mutate(row+5L,65535UL,2U);
    mutate(row+10L,255UL,1U);
    check(dms_d1_pig_metadata_with_projectiles(fixture,&m,NULL,NULL,NULL,&q),
        "optional projectile rows");
    check(m.weapons==21U && q.row[20].render==255U && q.row[20].shape_ok &&
        q.row[20].sound_ok && q.row[20].paging_ok && q.picture_ok[20],
        "invisible row and resident bitmap");
    check(q.row[20].physics_ok==0U && !memcmp(&q.row[21],&zero.row[21],sizeof(q.row[21])),
        "no generic physics or undeclared data");
    mutate(row+113L,65535UL,2U);
    check(dms_d1_pig_metadata_with_projectiles(fixture,&m,NULL,NULL,NULL,&q) &&
        !q.picture_ok[20] && !q.row[20].paging_ok && q.row[20].shape_ok,
        "picture defect distinct from render");
    mutate(0L,0xffffffffUL,4U);
    check(!dms_d1_pig_metadata_with_projectiles(fixture,&m,NULL,NULL,NULL,&q) &&
        !memcmp(&q,&zero,sizeof(q)), "failed read clears projectile output");
    check(build(), "restore fixture after projectile summary");
}

static void wall_metadata(void)
{
    DmsD1PigMetadata m;
    DmsD1WallMetadata w, zero;
    const long row = 36460L + 25L*66L;
    memset(&zero, 0, sizeof(zero));
    check(build(), "wall metadata fixture");
    mutate(row + 50L, 4UL, 2U);
    check(dms_d1_pig_metadata_with_walls(fixture, &m, NULL, &w), "wall metadata read");
    check(m.wall_frames[25] == 7U && w.row[25].paging_ok &&
        w.row[25].frame_write_ok && w.row[25].open_sound_ok &&
        w.row[25].close_sound_ok && !w.row[25].explodes, "primary texture zero allowed");
    check(w.row[0].paging_ok && !w.row[0].frame_write_ok,
        "sparse unused clip has empty paging loop");
    mutate(row + 50L, 1UL, 2U);
    check(dms_d1_pig_metadata_with_walls(fixture, &m, NULL, &w) &&
        w.row[25].paging_ok && !w.row[25].frame_write_ok && w.row[25].explodes,
        "zero is pageable but not an overlay frame");
    mutate(row + 50L, 4UL, 2U);
    mutate(row + 18L, 584UL, 2U);
    check(dms_d1_pig_metadata_with_walls(fixture, &m, NULL, &w) &&
        !w.row[25].paging_ok && !w.row[25].frame_write_ok, "last frame texture range");
    mutate(row + 18L, 583UL, 2U);
    mutate(row + 20L, 65535UL, 2U);
    mutate(row + 46L, 250UL, 2U);
    mutate(row + 48L, 32768UL, 2U);
    check(dms_d1_pig_metadata_with_walls(fixture, &m, NULL, &w) &&
        w.row[25].paging_ok && w.row[25].frame_write_ok &&
        !w.row[25].open_sound_ok && w.row[25].close_sound_ok,
        "unused frame and signed sound sentinels");
    mutate(69132L - 6640L + 1824L + 31L, 250UL, 1U);
    check(dms_d1_pig_metadata_with_walls(fixture, &m, NULL, &w) &&
        !w.explosion_sound_ok && w.badass_sound_ok, "fixed wall explosion sound");
    mutate(row + 4L, 21UL, 2U);
    check(!dms_d1_pig_metadata_with_walls(fixture, &m, NULL, &w) &&
        !memcmp(&w, &zero, sizeof(w)), "failed metadata clears partial wall summary");
    check(build(), "restore fixture after wall summary");
}

static void actor_metadata(void)
{
    DmsD1PigMetadata m;
    DmsD1ActorMetadata a;
    DmsD1PowerupBitmapMetadata p;
    check(build_robot_models(1U,1U), "build actor reference fixture");
    mutate(38444L,1UL,4U);
    mutate(38444L+112L,65535UL,2U);
    mutate(38444L+114L,250UL,2U);
    mutate(38444L+116L,70UL,2U);
    mutate(38444L+118L,65534UL,2U);
    mutate(38444L+120L,0x8000UL,2U);
    mutate(61286L+4L,250UL,4U);
    mutate(61286L+16L+4L,0xffffffffUL,4U);
    check(dms_d1_pig_metadata_with_actors(fixture,&m,NULL,NULL,&p,NULL,NULL,&a),
        "actor metadata with independent optional outputs");
    check(a.robot[0].model==1U && a.robot[0].exp1==254U &&
        a.robot[0].exp2==255U, "actor model and signed clip categories");
    check(!a.robot[0].hit_sound_ok && a.robot[0].death_sound_ok &&
        a.robot[0].weapon[0]==0U && a.robot[0].weapon[1]==128U,
        "actor sound and signed weapon fields");
    check(!a.pickup_sound_ok[0] && a.pickup_sound_ok[1],
        "physical pickup logical sound predicates");
    check(a.vclip_rod_ok[65] && p.vclip_blob_ok[65] && !a.vclip_rod_ok[64],
        "rod shape independent of flag, undefined clip not drawable");
    check(!a.robot[24].model && !a.robot[24].hit_sound_ok,
        "undeclared robot summary zero");
    mutate(4L,801UL,4U);
    check(!dms_d1_pig_metadata_with_actors(fixture,&m,NULL,NULL,&p,NULL,NULL,&a) &&
        !a.vclip_rod_ok[65] && !a.pickup_sound_ok[1] && !a.robot[0].model,
        "actor summary cleared on rejected input");
    check(build(), "restore ordinary fixture after actor checks");
}

static void integrated_metadata(void)
{
    static DmsD1ResourceSet set;
    DmsD1PigMetadata m;
    DmsD1ExplosionMetadata e;
    DmsD1ExplosionBitmapMetadata b;
    DmsD1ContainedMetadata c;
    DmsD1PowerupBitmapMetadata p;
    DmsD1PowerupExpiryMetadata x;
    DmsD1LifeDeathMetadata d;
    DmsD1SmartChildMetadata z;
    DmsD1ExplosionForceMetadata f;
    check(build_robot_models(1U,1U), "build combined PIG fixture");
    mutate(22912L+82L*10L+16L,250UL,2U);
    check(dms_d1_pig_resource_set(fixture,&set) &&
        dms_d1_pig_metadata_with_explosion_force(fixture,&m,&e,&b,&c,&p,&x,&d,&z,&f),
        "combined and prior PIG summaries");
    check(!memcmp(&set.basic,&m,sizeof(m)) && !memcmp(&set.explosion,&e,sizeof(e)) &&
        !memcmp(&set.bitmaps,&b,sizeof(b)) && !memcmp(&set.contained,&c,sizeof(c)) &&
        !memcmp(&set.powerups,&p,sizeof(p)) && !memcmp(&set.expiry,&x,sizeof(x)) &&
        !memcmp(&set.death,&d,sizeof(d)) && !memcmp(&set.smart,&z,sizeof(z)) &&
        !memcmp(&set.force,&f,sizeof(f)), "combined preserves all earlier fields");
    check(!set.morph_sound_ok, "combined morph sound independent of clip definition");
    mutate(38444L+297L,1UL,1U);
    mutate(38444L+486L*23L+297L,255UL,1U);
    mutate(38444L+486L*29L+297L,77UL,1U);
    check(dms_d1_pig_resource_set(fixture,&set) &&
        set.fvi.attack_type[0] == 1U && set.fvi.attack_type[23] == 255U &&
        !set.fvi.attack_type[29], "combined declared raw attack selectors");
    check(dms_d1_pig_snapshot_set(fixture,&set) &&
        set.fvi.attack_type[0] == 1U && set.fvi.attack_type[23] == 255U &&
        !set.fvi.attack_type[29] && !memcmp(&set.basic,&m,sizeof(m)),
        "prior snapshot profile reads same selector without changing basic summary");
    check(!dms_d1_pig_snapshot_set(NULL,&set) && !set.fvi.attack_type[0] &&
        !set.fvi.attack_type[23], "failed snapshot clears selectors");

    mutate(57832L+93L,1UL,4U);
    mutate(57832L+115L*29L+93L,0xffffffffUL,4U);
    check(dms_d1_pig_resource_set(fixture,&set) &&
        set.fvi.weapon_thrust_nonzero[0] &&
        set.fvi.weapon_thrust_nonzero[29] &&
        !set.fvi.weapon_thrust_nonzero[1], "combined weapon thrust truth selectors");
    check(dms_d1_pig_snapshot_set(fixture,&set) &&
        set.fvi.weapon_thrust_nonzero[0] &&
        set.fvi.weapon_thrust_nonzero[29], "snapshot weapon thrust selectors");
    check(!dms_d1_pig_snapshot_set(NULL,&set) &&
        !set.fvi.weapon_thrust_nonzero[0] && !set.fvi.weapon_thrust_nonzero[29],
        "failed snapshot clears weapon thrust flags");
    mutate(57828L,29UL,4U);
    check(dms_d1_pig_snapshot_set(fixture,&set) &&
        set.fvi.weapon_thrust_nonzero[0] &&
        !set.fvi.weapon_thrust_nonzero[29], "undeclared weapon thrust ignored");
    mutate(57832L+65L,0x80000000UL,4U);
    mutate(57832L+65L+16L,0x7fffffffUL,4U);
    mutate(57832L+115L*29L+65L,0x12345678UL,4U);
    check(dms_d1_pig_snapshot_set(fixture,&set) &&
        set.fvi.weapon_speed[0][0][3]==128U &&
        set.fvi.weapon_speed[0][4][3]==127U && set.fvi.weapon_speed[0][4][0]==255U &&
        !set.fvi.weapon_speed[29][0][0], "declared speed per difficulty; undeclared cleared");
    mutate(57828L,30UL,4U);
    check(dms_d1_pig_resource_set(fixture,&set) &&
        set.fvi.weapon_speed[29][0][0]==120U &&
        set.fvi.weapon_speed[29][0][3]==18U &&
        !set.fvi.weapon_speed[29][1][0], "combined speed row raw LE bytes");
    check(!dms_d1_pig_snapshot_set(NULL,&set) && !set.fvi.weapon_speed[0][0][3] &&
        !set.fvi.weapon_speed[29][0][0], "failure clears speed rows");
    mutate(22912L+82L*10L+16L,65535UL,2U);
    check(dms_d1_pig_resource_set(fixture,&set) && set.morph_sound_ok,
        "combined negative morph sound silent");
    check(!dms_d1_pig_resource_set(NULL,&set) && !set.basic.models &&
        !set.morph_sound_ok && !set.bitmaps.vclip_pages_ok[0], "combined failure clears output");
    check(!dms_d1_pig_resource_set(fixture,NULL), "combined null output");
    check(build(), "restore ordinary fixture after combined checks");
}

static int self_test(void)
{
    DmsD1PigMetadata m;
    check(build_robot_models(10U, 0U), "build valid robot metadata fixture");
    check(dms_d1_pig_metadata(fixture, &m), "valid metadata");
    check(m.textures == 584U && m.robots == 24U && m.weapons == 30U &&
          m.powerups == 28U && m.models == 1U, "resource counts");
    check(m.vclip_frames[65] == 10U && m.vclip_frames[0] == 0U, "sparse vclip with zero declared count");
    check(m.wall_frames[25] == 7U && m.wall_frames[0] == 0U, "sparse wall clip");
    check(m.homing[15] == 1U && m.homing[16] == 0U, "homing flag");
    check(m.boss_flags[0] == 0U && m.boss_flags[17] == 1U &&
          m.boss_flags[23] == 2U && m.boss_flags[29] == 0U,
          "packed boss flags, unused slot ignored");
    robot_capacity();
    joint_indices();
    model_bounds();
    parent_chains();
    effect_basics();
    critical_effects();
    destruction_paging();
    monitor_hit();
    sound_bounds();
    active_sound_references();
    bitmap_bounds();
    rle_bounds();
    object_bitmap_bounds();
    polygon_commands();
    point_definitions();
    polygon_execution();
    polygon_glow();
    morph_candidate();
    lod_bounds();
    override_metadata();
    inner_model_metadata();
    replacement_bounds();
    explosion_payload();
    player_weapon_metadata();
    projectile_metadata();
    wall_metadata();
    actor_metadata();
    integrated_metadata();
    mutate(4L, 801UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m) && m.textures == 0U, "count bound and cleared output");
    mutate(4L, 584UL, 4U);
    mutate(22916L, 31UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "invalid vclip frames");
    mutate(22916L, 0xffffffffUL, 4U);
    mutate(36464L, 21UL, 2U);
    check(!dms_d1_pig_metadata(fixture, &m), "invalid wall frames");
    mutate(36464L, 65535UL, 2U);
    mutate(61758L, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "model payload overflow");
    mutate(61758L, 5UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "metadata boundary mismatch");
    mutate(61758L, 4UL, 4U);
    mutate(69132L, 1UL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "truncated bitmap directory");
    mutate(69132L, 0UL, 4U);
    mutate(0L, 0xffffffffUL, 4U);
    check(!dms_d1_pig_metadata(fixture, &m), "invalid data offset");
    mutate(0L, 69132UL, 4U);
    check(dms_d1_pig_metadata(fixture, &m), "restored metadata");
    check(!dms_d1_pig_metadata(NULL, &m), "null input");
    check(!dms_d1_pig_metadata(fixture, NULL), "null output");
    check(remove(fixture) == 0, "remove fixture");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}

int main(int argc, char **argv)
{
    DmsD1PigMetadata m;
    unsigned int i, v = 0U, w = 0U;
    if (argc == 1) return self_test();
    if (argc != 2) return 2;
    if (!dms_d1_pig_metadata(argv[1], &m)) return 1;
    for (i = 0U; i < 70U; ++i) if (m.vclip_frames[i]) ++v;
    for (i = 0U; i < 30U; ++i) if (m.wall_frames[i]) ++w;
    printf("textures=%u robots=%u weapons=%u powerups=%u models=%u vclips=%u wallclips=%u\n",
        m.textures, m.robots, m.weapons, m.powerups, m.models, v, w);
    printf("homing:");
    for (i = 0U; i < m.weapons; ++i) if (m.homing[i]) printf(" %u", i);
    puts("");
    return 0;
}
