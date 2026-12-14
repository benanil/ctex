// ctex.h tests: float round trip, base64, writer/reader round trip and error handling
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int gWarnings; // the error tests expect warnings, count them instead of printing
#define CTEX_WARN(...) (gWarnings++)

#define CTEX_IMPLEMENTATION
#define CTEX_FFC_IMPLEMENTATION
#include "ctex.h"

static int gFails;
#define CHECK(x) do { if (!(x)) { gFails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } } while (0)

static uint32_t Rng(uint64_t* s) { *s ^= *s << 13; *s ^= *s >> 7; *s ^= *s << 17; return (uint32_t)(*s >> 16); }

// writes floats and reads them back, every finite float must come back bit exact
static void TestFloats(uint32_t count)
{
    uint64_t seed = 0x9E3779B97F4A7C15ull;
    uint32_t bad = 0, longest = 0;
    static const float specials[] = { 0.1f, -9.81f, 1.0f, 0.5f, 60.148574f, 1e-30f, 3.4e38f, 1.17549435e-38f, 1.4e-45f, 123456789.0f, 0.045f, -0.0f };
    const uint32_t numSpecials = sizeof(specials) / sizeof(specials[0]);
    for (uint32_t i = 0; i < numSpecials + count; i++)
    {
        float f;
        if (i < numSpecials) f = specials[i];
        else
        {
            uint32_t b = Rng(&seed) | (Rng(&seed) << 16);
            if ((b & 0x7F800000u) == 0x7F800000u) continue; // inf and nan are written as 0
            memcpy(&f, &b, 4);
        }
        char buf[64];
        uint32_t n = ctex__write_f32(buf, f);
        buf[n] = 0;
        float back = 0.0f;
        bool parsed = ctex__parse_f32(buf, buf + n, &back);
        if (!parsed || (memcmp(&back, &f, 4) != 0 && !(f == 0.0f && back == 0.0f)))
        {
            if (bad++ < 5) printf("float mismatch %.9g -> '%s' -> %.9g\n", f, buf, back);
        }
        if (n > longest) longest = n;
    }
    printf("floats: %u written, %u mismatches, longest %u chars\n", numSpecials + count, bad, longest);
    CHECK(bad == 0);

    char buf[64];
    buf[ctex__write_f32(buf, 0.1f)] = 0;   CHECK(strcmp(buf, "0.1") == 0);
    buf[ctex__write_f32(buf, -9.81f)] = 0; CHECK(strcmp(buf, "-9.81") == 0);
    buf[ctex__write_f32(buf, 3.4e38f)] = 0; CHECK(strcmp(buf, "3.4e38") == 0);
}

static void TestBase64(void)
{
    uint8_t src[64], back[64];
    char enc[128];
    for (uint32_t i = 0; i < 64; i++) src[i] = (uint8_t)(i * 97 + 13);
    for (uint32_t n = 0; n <= 64; n++)
    {
        size_t len = CTexBase64Encode(enc, src, n);
        CHECK(len == CTexBase64EncodedSize(n));
        CHECK(CTexBase64Decode(back, n, enc, len) == n);
        CHECK(memcmp(back, src, n) == 0);
        if (n) CHECK(CTexBase64Decode(back, n - 1, enc, len) == (size_t)-1); // destination too small
    }
    CHECK(CTexBase64Decode(back, 64, "TWFu", 4) == 3 && memcmp(back, "Man", 3) == 0);
    CHECK(CTexBase64Decode(back, 64, "TWE=", 4) == 2 && memcmp(back, "Ma", 2) == 0);
    CHECK(CTexBase64Decode(back, 64, "TQ==", 4) == 1 && back[0] == 'M');
    CHECK(CTexBase64Decode(back, 64, "TW!u", 4) == (size_t)-1);
    CHECK(CTexBase64Decode(back, 64, "TWF", 3) == (size_t)-1);
}

static void TestRoundTrip(void)
{
    const char* path = "ctex_roundtrip.txt";
    uint8_t blobs[7][16];
    for (uint32_t b = 0; b < 7; b++) for (uint32_t k = 0; k < 16; k++) blobs[b][k] = (uint8_t)(b * 37 + k * 11);

    CTexWriter w;
    CHECK(CTexWriterBegin(&w, path, "test", 3));
    CTexPushKey(&w, "ints"); CTexPushInt(&w, 0); CTexPushInt(&w, -42); CTexPushInt(&w, 9223372036854775807ll); CTexPushU64(&w, 18446744073709551615ull);
    float fs[3] = { 1.5f, -0.000123f, 3e20f };
    CTexPushKey(&w, "floats"); CTexPushF32s(&w, fs, 3);
    CTexPushKey(&w, "str"); CTexPushStr(&w, "a b \"q\" \\ C:\\x"); CTexPushStr(&w, ""); CTexPushStr(&w, "line\nbreak");
    CTexPushKey(&w, "named"); CTexPushInt(&w, 7); CTexPushIntNamed(&w, "a", 5); CTexPushStrNamed(&w, "s", "x=1 b=2"); CTexPushF32Named(&w, "b", 2.25f);
    for (uint32_t b = 0; b < 7; b++) CTexPushBlob(&w, "blob", blobs[b], b);
    CTexPushKey(&w, "end");
    CHECK(CTexWriterEnd(&w));

    // comments and blank lines are fine anywhere
    FILE* f = ctex__fopen(path, "ab");
    fputs("\n# trailing comment\n\n", f);
    fclose(f);

    CTexReader r;
    CHECK(CTexReaderOpen(&r, path, "test", 3));
    CHECK(r.version == 3);
    CHECK(CTexReadLine(&r, "ints"));
    CHECK(CTexReadInt(&r) == 0); CHECK(CTexReadInt(&r) == -42); CHECK(CTexReadInt(&r) == 9223372036854775807ll); CHECK(CTexReadU64(&r) == 18446744073709551615ull);
    CHECK(!CTexHasValue(&r));
    CHECK(CTexReadLine(&r, "floats"));
    float got[3];
    CTexReadF32s(&r, got, 3);
    CHECK(memcmp(got, fs, sizeof(fs)) == 0);
    char s[256];
    CHECK(CTexReadLine(&r, "str"));
    CTexReadStr(&r, s, sizeof(s)); CHECK(strcmp(s, "a b \"q\" \\ C:\\x") == 0);
    CHECK(CTexReadStr(&r, s, sizeof(s)) == 0 && s[0] == 0 && !r.failed);
    CTexReadStr(&r, s, sizeof(s)); CHECK(strcmp(s, "line\nbreak") == 0);
    CHECK(CTexReadLine(&r, "named"));
    int64_t a = 0, missing = 99;
    float b = 0;
    CHECK(CTexReadF32Named(&r, "b", &b) && b == 2.25f);
    CHECK(CTexReadIntNamed(&r, "a", &a) && a == 5);
    CHECK(!CTexReadIntNamed(&r, "x", &missing) && missing == 99); // "x=1" inside the quoted string is not a field
    CHECK(CTexReadStrNamed(&r, "s", s, sizeof(s)) && strcmp(s, "x=1 b=2") == 0);
    for (uint32_t k = 0; k < 7; k++)
    {
        uint8_t out[16] = { 0 };
        CHECK(CTexReadBlob(&r, "blob", out, k));
        CHECK(memcmp(out, blobs[k], k) == 0);
    }
    CHECK(CTexReadLine(&r, "end"));
    CHECK(!CTexNextLine(&r));
    CHECK(!r.failed);
    CTexReaderClose(&r);

    // version, magic and value errors
    int warnings = gWarnings;
    CHECK(!CTexReaderOpen(&r, path, "test", 2)); CTexReaderClose(&r);
    CHECK(!CTexReaderOpen(&r, path, "other", 9)); CTexReaderClose(&r);
    CHECK(!CTexReaderOpen(&r, "missing_file.txt", "test", 1)); CTexReaderClose(&r);
    CTexReaderFromText(&r, "a 1.5x\nb 2\n");
    CHECK(CTexReadLine(&r, "a")); CTexReadF32(&r); CHECK(r.failed);
    CHECK(!CTexNextLine(&r)); // sticky
    CTexReaderFromText(&r, "  # only\n\n  key   \"unterminated\n");
    CHECK(CTexNextLine(&r) && CTexKeyIs(&r, "key")); CTexReadStr(&r, s, sizeof(s)); CHECK(r.failed);
    CTexReaderFromText(&r, "count 5\n");
    CHECK(CTexReadCount(&r, "count", 4) == 0 && r.failed);
    CTexReaderFromText(&r, "a 1\n");
    CHECK(!CTexReadLine(&r, "b") && r.failed);
    CHECK(gWarnings > warnings);
    remove(path);
}

static void TestKeyHash(void)
{
    CTexReader r;
    CTexReaderFromText(&r, "gravity 1\n  sleep 0 # comment\nthis_key_is_longer_than_the_sixty_four_byte_key_buffer_of_the_reader_struct 2\n");
    CHECK(CTexNextLine(&r) && r.keyHash == CTexHashKey("gravity") && CTexKeyIs(&r, "gravity"));
    CHECK(r.keyHash != CTexHashKey("sleep"));
    CHECK(CTexNextLine(&r) && r.keyHash == CTexHashKey("sleep"));
    CHECK(CTexNextLine(&r) && r.keyHash == CTexHashKey("this_key_is_longer_than_the_sixty_four_byte_key_buffer_of_the_reader_struct"));
    CHECK(!CTexNextLine(&r) && r.keyHash == 0u);
    CHECK(CTexHashKey("") == 2166136261u);
    CHECK(CTexHashKey("a") == 0xE40C292Cu); // FNV-1a reference value
}

// a failed write keeps the old file
static void TestKeepsOldFile(void)
{
    const char* path = "ctex_keep.txt";
    CTexWriter w;
    CHECK(CTexWriterBegin(&w, path, "keep", 1));
    CTexPushKey(&w, "value"); CTexPushInt(&w, 1);
    CHECK(CTexWriterEnd(&w));

    char longString[CTEX_MAX_STRING + 2];
    memset(longString, 'x', sizeof(longString) - 1);
    longString[sizeof(longString) - 1] = 0;
    CHECK(CTexWriterBegin(&w, path, "keep", 1));
    CTexPushKey(&w, "value"); CTexPushInt(&w, 2);
    CTexPushStr(&w, longString); // over CTEX_MAX_STRING, fails the write
    CHECK(!CTexWriterEnd(&w));

    CTexReader r;
    CHECK(CTexReaderOpen(&r, path, "keep", 1));
    CHECK(CTexReadLine(&r, "value") && CTexReadInt(&r) == 1);
    CTexReaderClose(&r);
    remove(path);
}

int main(int argc, char** argv)
{
    uint32_t floats = argc > 1 ? (uint32_t)strtoul(argv[1], NULL, 10) : 1000000u;
    TestBase64();
    TestFloats(floats);
    TestRoundTrip();
    TestKeyHash();
    TestKeepsOldFile();
    printf(gFails ? "FAILED %d\n" : "ALL PASSED\n", gFails);
    return gFails != 0;
}
