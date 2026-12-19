#include <induct/pixel.h>
#include <induct/rect.h>
#include <induct/region.h>
#include <induct/utf8.h>

#ifdef INDUCT_TESTING

#include <stdbool.h>
#include <string.h>
#include <time.h>

#include "cache.h"
#include "test.h"

int inductTestFailures = 0;
reduct_t* inductTestReduct = NULL;

typedef struct
{
    const char* name;
    induct_test_func_t func;
} induct_test_entry_t;

#define INDUCT_TEST_MAX 256

static induct_test_entry_t inductTestEntries[INDUCT_TEST_MAX];
static uint32_t inductTestCount = 0;

void induct_test_register(const char* name, induct_test_func_t func)
{
    if (inductTestCount >= INDUCT_TEST_MAX)
    {
        fprintf(stderr, "induct: test registry: too many tests\n");
        abort();
    }
    inductTestEntries[inductTestCount].name = name;
    inductTestEntries[inductTestCount].func = func;
    inductTestCount++;
}

static int induct_test_name_compare(const void* left, const void* right)
{
    const induct_test_entry_t* leftTest = *(const induct_test_entry_t* const*)left;
    const induct_test_entry_t* rightTest = *(const induct_test_entry_t* const*)right;
    return strcmp(leftTest->name, rightTest->name);
}

static uint32_t induct_test_run_all(void)
{
    const induct_test_entry_t** tests = malloc(inductTestCount * sizeof(induct_test_entry_t*));
    if (tests == NULL)
    {
        fprintf(stderr, "induct: test runner: out of memory\n");
        abort();
    }

    for (uint32_t i = 0; i < inductTestCount; i++)
    {
        tests[i] = &inductTestEntries[i];
    }
    qsort(tests, inductTestCount, sizeof(induct_test_entry_t*), induct_test_name_compare);

    for (uint32_t i = 1; i < inductTestCount; i++)
    {
        if (strcmp(tests[i - 1]->name, tests[i]->name) == 0)
        {
            fprintf(stderr, "induct: duplicate test name '%s'\n", tests[i]->name);
            abort();
        }
    }

    uint32_t ran = 0;
    for (uint32_t i = 0; i < inductTestCount; i++)
    {
        const induct_test_entry_t* test = tests[i];

        printf("[ RUN  ] %s...\n", test->name);
        int failuresBefore = inductTestFailures;
        test->func();
        if (inductTestFailures == failuresBefore)
        {
            printf("[ PASS ] %s\n", test->name);
        }
        else
        {
            printf("[ FAIL ] %s\n", test->name);
        }
        ran++;
    }

    printf("----------------------------------------\n");
    printf("%u of %u tests run, %d failed\n", ran, inductTestCount, inductTestFailures);
    free(tests);
    inductTestCount = 0;
    return (uint32_t)inductTestFailures;
}

INDUCT_TEST_DEFINE(framework_canary)
{
}

void induct_test_run(reduct_t* reduct)
{
    inductTestReduct = reduct;
    printf("induct: running the test suite\n");
    uint32_t failures = induct_test_run_all();
    if (failures != 0)
    {
        REDUCT_ERROR_THROW(reduct, "the induct test suite failed with %u failure(s)", failures);
    }
}

INDUCT_TEST_DEFINE(rect_intersection)
{
    induct_rect_t a = INDUCT_RECT(0, 0, 100, 100);
    induct_rect_t b = INDUCT_RECT(50, 50, 100, 100);
    INDUCT_TEST_ASSERT(INDUCT_RECT_OVERLAP(a, b));
    INDUCT_TEST_ASSERT(INDUCT_RECT_OVERLAP_STRICT(a, b));
    INDUCT_TEST_ASSERT_RECT(INDUCT_RECT_INTERSECTION(a, b), 50, 50, 100, 100);

    induct_rect_t disjoint = INDUCT_RECT(200, 200, 10, 10);
    INDUCT_TEST_ASSERT(!INDUCT_RECT_OVERLAP(a, disjoint));
    INDUCT_TEST_ASSERT(!INDUCT_RECT_OVERLAP_STRICT(a, disjoint));
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(INDUCT_RECT_INTERSECTION(a, disjoint)));

    induct_rect_t touching = INDUCT_RECT(100, 0, 100, 100);
    INDUCT_TEST_ASSERT(INDUCT_RECT_OVERLAP(a, touching));
    INDUCT_TEST_ASSERT(!INDUCT_RECT_OVERLAP_STRICT(a, touching));
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(INDUCT_RECT_INTERSECTION(a, touching)));
}

INDUCT_TEST_DEFINE(rect_union_and_contains)
{
    induct_rect_t a = INDUCT_RECT(0, 0, 10, 10);
    induct_rect_t b = INDUCT_RECT(5, 5, 15, 15);
    INDUCT_TEST_ASSERT_RECT(INDUCT_RECT_UNION(a, b), 0, 0, 20, 20);

    INDUCT_TEST_ASSERT(INDUCT_RECT_CONTAINS(a, 0, 0));
    INDUCT_TEST_ASSERT(INDUCT_RECT_CONTAINS(a, 9.5, 9.5));
    INDUCT_TEST_ASSERT(!INDUCT_RECT_CONTAINS(a, 10, 10));
    INDUCT_TEST_ASSERT(!INDUCT_RECT_CONTAINS(a, -0.5, 5));
}

INDUCT_TEST_DEFINE(rect_difference)
{
    induct_rect_t a = INDUCT_RECT(0, 0, 100, 100);
    induct_rect_difference_t diff;

    induct_rect_difference(&diff, a, INDUCT_RECT(200, 200, 10, 10));
    INDUCT_TEST_ASSERT_EQ(diff.count, 1);
    INDUCT_TEST_ASSERT_RECT(diff.rects[0], 0, 0, 100, 100);

    induct_rect_difference(&diff, a, INDUCT_RECT(-10, -10, 120, 120));
    INDUCT_TEST_ASSERT_EQ(diff.count, 0);

    induct_rect_difference(&diff, a, INDUCT_RECT(0, 40, 100, 20));
    INDUCT_TEST_ASSERT_EQ(diff.count, 2);
    INDUCT_TEST_ASSERT_RECT(diff.rects[0], 0, 0, 100, 40);
    INDUCT_TEST_ASSERT_RECT(diff.rects[1], 0, 60, 100, 100);

    induct_rect_difference(&diff, a, INDUCT_RECT(25, 25, 50, 50));
    INDUCT_TEST_ASSERT_EQ(diff.count, 4);
    INDUCT_TEST_ASSERT_RECT(diff.rects[0], 0, 0, 100, 25);
    INDUCT_TEST_ASSERT_RECT(diff.rects[1], 0, 75, 100, 100);
    INDUCT_TEST_ASSERT_RECT(diff.rects[2], 0, 25, 25, 75);
    INDUCT_TEST_ASSERT_RECT(diff.rects[3], 75, 25, 100, 75);

    induct_rect_difference(&diff, a, INDUCT_RECT(-50, 0, 100, 200));
    INDUCT_TEST_ASSERT_EQ(diff.count, 1);
    INDUCT_TEST_ASSERT_RECT(diff.rects[0], 50, 0, 100, 100);
}

INDUCT_TEST_DEFINE(rect_clip_dual)
{
    induct_rect_t dest = INDUCT_RECT(10, 10, 40, 40);
    induct_rect_t src = INDUCT_RECT(0, 0, 40, 40);
    INDUCT_TEST_ASSERT(induct_rect_clip_dual(INDUCT_RECT(0, 0, 100, 100), INDUCT_RECT(0, 0, 100, 100), &dest, &src));
    INDUCT_TEST_ASSERT_RECT(dest, 10, 10, 50, 50);
    INDUCT_TEST_ASSERT_RECT(src, 0, 0, 40, 40);

    dest = INDUCT_RECT(-10, -10, 100, 100);
    src = INDUCT_RECT(0, 0, 100, 100);
    INDUCT_TEST_ASSERT(induct_rect_clip_dual(INDUCT_RECT(0, 0, 200, 200), INDUCT_RECT(0, 0, 100, 100), &dest, &src));
    INDUCT_TEST_ASSERT_RECT(dest, 0, 0, 90, 90);
    INDUCT_TEST_ASSERT_RECT(src, 10, 10, 100, 100);

    dest = INDUCT_RECT(10, 10, 40, 40);
    src = INDUCT_RECT(5, 5, 40, 40);
    INDUCT_TEST_ASSERT(induct_rect_clip_dual(INDUCT_RECT(0, 0, 100, 100), INDUCT_RECT(10, 10, 100, 100), &dest, &src));
    INDUCT_TEST_ASSERT_RECT(dest, 15, 15, 50, 50);
    INDUCT_TEST_ASSERT_RECT(src, 10, 10, 45, 45);

    dest = INDUCT_RECT(300, 0, 100, 100);
    src = INDUCT_RECT(0, 0, 100, 100);
    INDUCT_TEST_ASSERT(!induct_rect_clip_dual(INDUCT_RECT(0, 0, 200, 200), INDUCT_RECT(0, 0, 100, 100), &dest, &src));
}

INDUCT_TEST_DEFINE(region_add_and_merge)
{
    induct_region_t region = INDUCT_REGION();

    induct_region_add(&region, INDUCT_RECT(10, 10, 0, 10));
    INDUCT_TEST_ASSERT_EQ(region.count, 0);

    induct_region_add(&region, INDUCT_RECT(0, 0, 10, 10));
    induct_region_add(&region, INDUCT_RECT(5, 5, 15, 15));
    INDUCT_TEST_ASSERT_EQ(region.count, 1);
    INDUCT_TEST_ASSERT_RECT(region.rects[0], 0, 0, 20, 20);

    induct_region_add(&region, INDUCT_RECT(20, 0, 10, 10));
    INDUCT_TEST_ASSERT_EQ(region.count, 2);
    INDUCT_TEST_ASSERT_RECT(region.rects[0], 0, 0, 20, 20);
    INDUCT_TEST_ASSERT_RECT(region.rects[1], 20, 0, 30, 10);
}

INDUCT_TEST_DEFINE(region_transitive_merge)
{
    induct_region_t region = INDUCT_REGION();
    induct_region_add(&region, INDUCT_RECT(0, 0, 10, 10));
    induct_region_add(&region, INDUCT_RECT(20, 0, 10, 10));
    INDUCT_TEST_ASSERT_EQ(region.count, 2);

    induct_region_add(&region, INDUCT_RECT(5, 0, 20, 10));
    INDUCT_TEST_ASSERT_EQ(region.count, 1);
    INDUCT_TEST_ASSERT_RECT(region.rects[0], 0, 0, 30, 10);
}

INDUCT_TEST_DEFINE(region_subtract)
{
    induct_region_t region = INDUCT_REGION();
    induct_region_add(&region, INDUCT_RECT(0, 0, 100, 100));

    induct_region_subtract(&region, INDUCT_RECT(200, 200, 10, 10));
    INDUCT_TEST_ASSERT_EQ(region.count, 1);
    INDUCT_TEST_ASSERT_RECT(region.rects[0], 0, 0, 100, 100);

    induct_region_subtract(&region, INDUCT_RECT(0, 40, 100, 20));
    INDUCT_TEST_ASSERT_EQ(region.count, 2);
    INDUCT_TEST_ASSERT_RECT(region.rects[0], 0, 0, 100, 40);
    INDUCT_TEST_ASSERT_RECT(region.rects[1], 0, 60, 100, 100);

    induct_region_subtract(&region, INDUCT_RECT(-10, -10, 120, 120));
    INDUCT_TEST_ASSERT_EQ(region.count, 0);

    induct_region_add(&region, INDUCT_RECT(0, 0, 10, 10));
    induct_region_add(&region, INDUCT_RECT(20, 0, 10, 10));
    induct_region_subtract(&region, INDUCT_RECT(5, 0, 20, 10));
    INDUCT_TEST_ASSERT_EQ(region.count, 2);
    INDUCT_TEST_ASSERT_RECT(region.rects[0], 0, 0, 5, 10);
    INDUCT_TEST_ASSERT_RECT(region.rects[1], 25, 0, 30, 10);
}

INDUCT_TEST_DEFINE(region_overflow)
{
    induct_region_t region = INDUCT_REGION();

    for (uint32_t i = 0; i < (uint32_t)INDUCT_REGION_MAX_RECTS; i++)
    {
        induct_region_add(&region, INDUCT_RECT((double)i, 0, 1, 1));
    }
    INDUCT_TEST_ASSERT_EQ(region.count, (uint32_t)INDUCT_REGION_MAX_RECTS);

    induct_region_add(&region, INDUCT_RECT((double)INDUCT_REGION_MAX_RECTS, 0, 1, 1));
    INDUCT_TEST_ASSERT_EQ(region.count, 1);
    INDUCT_TEST_ASSERT_RECT(region.rects[0], 0, 0, (double)INDUCT_REGION_MAX_RECTS + 1, 1);
}

INDUCT_TEST_DEFINE(utf8_decode_valid_and_invalid)
{
    uint32_t codepoint = 0;
    size_t length = 0;

    INDUCT_TEST_ASSERT(!induct_utf8_decode("", 0, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0);
    INDUCT_TEST_ASSERT_EQ(length, 0);

    const char zero[] = "\0";
    INDUCT_TEST_ASSERT(induct_utf8_decode(zero, 1, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0);
    INDUCT_TEST_ASSERT_EQ(length, 1);

    INDUCT_TEST_ASSERT(induct_utf8_decode("A", 1, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0x41);
    INDUCT_TEST_ASSERT_EQ(length, 1);

    INDUCT_TEST_ASSERT(induct_utf8_decode("\xC3\xA9", 2, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0xE9);
    INDUCT_TEST_ASSERT_EQ(length, 2);

    INDUCT_TEST_ASSERT(induct_utf8_decode("\xE2\x82\xAC", 3, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0x20AC);
    INDUCT_TEST_ASSERT_EQ(length, 3);

    INDUCT_TEST_ASSERT(induct_utf8_decode("\xF0\x9F\x98\x80", 4, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0x1F600);
    INDUCT_TEST_ASSERT_EQ(length, 4);

    INDUCT_TEST_ASSERT(induct_utf8_decode("\xEF\xBF\xBD", 3, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, INDUCT_UTF8_REPLACEMENT);
    INDUCT_TEST_ASSERT_EQ(length, 3);

    const char* invalid[] = {
        "\x80",
        "\xC0\x80",
        "\xC1\xBF",
        "\xC3\x28",
        "\xC3",
        "\xE0\x80\x80",
        "\xED\xA0\x80",
        "\xE2\x82",
        "\xF0\x80\x80\x80",
        "\xF4\x90\x80\x80",
        "\xF0\x9F"
    };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++)
    {
        INDUCT_TEST_ASSERT(!induct_utf8_decode(invalid[i], strlen(invalid[i]), &codepoint, &length));
        INDUCT_TEST_ASSERT_EQ(codepoint, INDUCT_UTF8_REPLACEMENT);
        INDUCT_TEST_ASSERT_EQ(length, 1);
    }

    INDUCT_TEST_ASSERT(!induct_utf8_decode("\xE2\x82\xAC", 2, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, INDUCT_UTF8_REPLACEMENT);
    INDUCT_TEST_ASSERT_EQ(length, 1);
}

INDUCT_TEST_DEFINE(utf8_encode_valid_and_invalid)
{
    char out[4] = {0};

    INDUCT_TEST_ASSERT_EQ(induct_utf8_encode(0x41, out), 1);
    INDUCT_TEST_ASSERT_EQ(out[0], 'A');

    INDUCT_TEST_ASSERT_EQ(induct_utf8_encode(0x7FF, out), 2);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[0], 0xDF);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[1], 0xBF);

    INDUCT_TEST_ASSERT_EQ(induct_utf8_encode(0x800, out), 3);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[0], 0xE0);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[1], 0xA0);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[2], 0x80);

    INDUCT_TEST_ASSERT_EQ(induct_utf8_encode(0x1F600, out), 4);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[0], 0xF0);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[1], 0x9F);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[2], 0x98);
    INDUCT_TEST_ASSERT_EQ((uint8_t)out[3], 0x80);

    INDUCT_TEST_ASSERT_EQ(induct_utf8_encode(0, out), 1);
    INDUCT_TEST_ASSERT_EQ(out[0], 0);

    INDUCT_TEST_ASSERT_EQ(induct_utf8_encode(0xD800, out), 0);
    INDUCT_TEST_ASSERT_EQ(induct_utf8_encode(0xDFFF, out), 0);
    INDUCT_TEST_ASSERT_EQ(induct_utf8_encode(0x110000, out), 0);
}

INDUCT_TEST_DEFINE(utf8_validate_and_prev)
{
    INDUCT_TEST_ASSERT(induct_utf8_validate("", 0));
    INDUCT_TEST_ASSERT(induct_utf8_validate("Hello, world", strlen("Hello, world")));
    INDUCT_TEST_ASSERT(
        induct_utf8_validate("A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80", strlen("A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80")));
    INDUCT_TEST_ASSERT(!induct_utf8_validate("A\xC3\x28", strlen("A\xC3\x28")));
    INDUCT_TEST_ASSERT(!induct_utf8_validate("\x80", 1));
    INDUCT_TEST_ASSERT(!induct_utf8_validate("\xF0\x9F", 2));
    INDUCT_TEST_ASSERT(!induct_utf8_validate("\xE2\x82\xAC", 2));
    INDUCT_TEST_ASSERT(induct_utf8_validate("\0", 1));

    const char* text = "A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80";
    const size_t size = strlen(text);

    size_t position = induct_utf8_prev(text, size, size);
    INDUCT_TEST_ASSERT_EQ(position, size - 4);
    position = induct_utf8_prev(text, size, position);
    INDUCT_TEST_ASSERT_EQ(position, size - 7);
    position = induct_utf8_prev(text, size, position);
    INDUCT_TEST_ASSERT_EQ(position, size - 9);
    position = induct_utf8_prev(text, size, position);
    INDUCT_TEST_ASSERT_EQ(position, 0);
    INDUCT_TEST_ASSERT_EQ(induct_utf8_prev(text, size, 0), 0);

    INDUCT_TEST_ASSERT_EQ(induct_utf8_prev("a\xFF", 2, 2), 1);
    INDUCT_TEST_ASSERT_EQ(induct_utf8_prev("a\x80", 2, 2), 1);
    INDUCT_TEST_ASSERT_EQ(induct_utf8_prev("\xC3\xA9", 2, 2), 0);
}

INDUCT_TEST_DEFINE(pixel_packing)
{
    induct_pixel_t pixel = INDUCT_PIXEL(0x11, 0x22, 0x33, 0x44);
    INDUCT_TEST_ASSERT_EQ(pixel.argb, 0x11223344);
    INDUCT_TEST_ASSERT_EQ(pixel.a, 0x11);
    INDUCT_TEST_ASSERT_EQ(pixel.r, 0x22);
    INDUCT_TEST_ASSERT_EQ(pixel.g, 0x33);
    INDUCT_TEST_ASSERT_EQ(pixel.b, 0x44);

    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_WHITE.argb, 0xFFFFFFFF);
    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_BLACK.argb, 0xFF000000);
    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_TRANSPARENT.argb, 0x00000000);
}

INDUCT_TEST_DEFINE(pixel_lerp)
{
    induct_pixel_t black = INDUCT_PIXEL(255, 0, 0, 0);
    induct_pixel_t white = INDUCT_PIXEL(255, 255, 255, 255);

    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_LERP(black, white, 0.0).argb, black.argb);
    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_LERP(black, white, 1.0).argb, white.argb);
    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_LERP(black, white, -1.0).argb, black.argb);
    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_LERP(black, white, 2.0).argb, white.argb);

    induct_pixel_t halfway = INDUCT_PIXEL_LERP(black, white, 0.5);
    INDUCT_TEST_ASSERT_EQ(halfway.r, 180);
    INDUCT_TEST_ASSERT_EQ(halfway.g, 180);
    INDUCT_TEST_ASSERT_EQ(halfway.b, 180);
    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_LERP(black, white, 0.25).r, 127);

    induct_pixel_t transparent = INDUCT_PIXEL(0, 255, 255, 255);
    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_LERP(transparent, white, 0.5).a, 128);

    induct_pixel_t transparentBlack = INDUCT_PIXEL(0, 0, 0, 0);
    induct_pixel_t fadedWhite = INDUCT_PIXEL_LERP(transparentBlack, white, 0.5);
    INDUCT_TEST_ASSERT_EQ(fadedWhite.a, 128);
    INDUCT_TEST_ASSERT_EQ(fadedWhite.r, 255);
}

INDUCT_TEST_DEFINE(pixel_blend)
{
    induct_pixel_t opaqueBlack = INDUCT_PIXEL(255, 0, 0, 0);
    induct_pixel_t transparent = INDUCT_PIXEL(0, 0, 0, 0);
    induct_pixel_t opaqueRed = INDUCT_PIXEL(255, 255, 0, 0);
    induct_pixel_t halfwayRed = INDUCT_PIXEL(128, 255, 0, 0);
    induct_pixel_t halfwayBlack = INDUCT_PIXEL(128, 0, 0, 0);

    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_BLEND(opaqueBlack, transparent).argb, opaqueBlack.argb);

    INDUCT_TEST_ASSERT_EQ(INDUCT_PIXEL_BLEND(halfwayBlack, opaqueRed).argb, opaqueRed.argb);

    induct_pixel_t result = INDUCT_PIXEL_BLEND(opaqueBlack, halfwayRed);
    INDUCT_TEST_ASSERT_EQ(result.r, 180);
    INDUCT_TEST_ASSERT_EQ(result.g, 0);
    INDUCT_TEST_ASSERT_EQ(result.b, 0);
    INDUCT_TEST_ASSERT_EQ(result.a, 255);

    result = INDUCT_PIXEL_BLEND(halfwayBlack, halfwayRed);
    INDUCT_TEST_ASSERT_EQ(result.r, 208);
    INDUCT_TEST_ASSERT_EQ(result.a, 192);

    result = INDUCT_PIXEL_BLEND(transparent, halfwayRed);
    INDUCT_TEST_ASSERT_EQ(result.r, 255);
    INDUCT_TEST_ASSERT_EQ(result.g, 0);
    INDUCT_TEST_ASSERT_EQ(result.b, 0);
    INDUCT_TEST_ASSERT_EQ(result.a, 128);
}

#endif
