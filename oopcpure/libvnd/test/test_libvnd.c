/*
 * test_libvnd.c - Known-Answer Tests (KATs) for the LibVnd primitives.
 *
 * The library under test is (to become) libc-free. This TEST harness, however,
 * deliberately uses the platform libc (memcpy/memmove/memcmp/memset/strlen/
 * strcmp) purely as a REFERENCE ORACLE to validate behaviour. The harness is
 * not part of the shippable library.
 *
 * Focus: the correctness fixes applied on 2026-07-10
 *   - Memcpy   : 64-bit overlap test (memmove-safe)
 *   - Memcmp   : signed result + LP64 word step
 *   - Memccpy  : return on token-not-found
 *   - Memimem  : case-insensitive fast paths + Two-Way
 *   - Strchr   : correct return / stops at terminator
 *   - Strlen   : compiles / length
 *   - Strcat_s : anti-overflow bounds check
 *   - Setmem_s : multi-byte pattern (divisible + exponential paths)
 */
#include "DataTypeLib.h"
#include "Memcpy.h"
#include "Memcpy_s.h"
#include "Memccpy.h"
#include "Memchr.h"
#include "Memcmp.h"
#include "Memicmp.h"
#include "Memmem.h"
#include "Memimem.h"
#include "Setmem.h"
#include "Setmem_s.h"
#include "SetmemType.h"
#include "Strlen.h"
#include "Strchr.h"
#include "Strcat.h"
#include "Strcat_s.h"
#include "Strcmp.h"
#include "Strncmp.h"
#include "Strcpy.h"
#include "Strncpy.h"
#include "Strstr.h"

/* DataTypeLib.h aliases memset -> Setmem. Undo it here so the harness links the
   genuine libc memset/... as an INDEPENDENT reference oracle (and so <string.h>
   can declare them without the macro mangling the prototype). */
#undef memset

#include <stdio.h>
#include <string.h>

/* OOPCpure bitmap allocator under test (multi-instance class in LibVnd). */
#include "Class_DinMem.h"

/* OOPCpure converted VNDBS classes exercised by the sort+search KAT. Their
   MALLOC_CLASS/FREE_CLASS binding (QuickSort pivot scratch) is supplied to
   Class_QuickSort.c via the force-included oopc_qsort_heap_bind.h; in THIS TU
   MALLOC_CLASS stays the Class_DinMem inert stub (the harness only calls the
   methods, never the allocator macro directly). */
#include "Class_QuickSort.h"
#include "Class_BinarySearch.h"

/* SetmemType.h emits the generator macros but not the declarations; declare the
   type-safe setters we exercise here. */
DECLARE_SETMEM_FUNC(Int32, Int32)
DECLARE_SETMEM_FUNC(UInt8, UInt8)

static int g_pass = 0;
static int g_fail = 0;

static void check(int cond, const char *what, int line)
{
    if (cond)
    {
        g_pass++;
    }
    else
    {
        g_fail++;
        printf("  FAIL (line %d): %s\n", line, what);
    }
}
#define CHECK(cond) check((cond), #cond, __LINE__)

static int sgn(int v) { return (v > 0) - (v < 0); }

/* Deterministic byte generator (no libc rand, no time). */
static unsigned g_lcg = 0x12345678u;
static unsigned char nextByteAZ(void)
{
    g_lcg = g_lcg * 1103515245u + 12345u;
    return (unsigned char)('A' + ((g_lcg >> 16) % 26u));
}

/* ------------------------------------------------------------------ */
static void test_memcpy(void)
{
    static unsigned char src[600];
    static unsigned char buf[600];
    static unsigned char ref[600];
    int sizes[] = { 0, 1, 2, 3, 7, 8, 15, 16, 31, 32, 33, 64, 100, 255, 256, 300 };
    int si, soff, doff, i;

    printf("Memcpy...\n");
    for (i = 0; i < 600; i++)
    {
        src[i] = (unsigned char)(i * 7 + 3);
    }

    /* Non-overlapping copies across sizes and src/dst misalignment vs libc. */
    for (soff = 0; soff < 8; soff++)
    {
        for (doff = 0; doff < 8; doff++)
        {
            for (si = 0; si < (int)(sizeof(sizes) / sizeof(sizes[0])); si++)
            {
                int n = sizes[si];
                void *r;
                if (soff + n >= 600 || doff + n >= 600)
                {
                    continue;
                }
                memset(buf, 0xCC, sizeof(buf));
                memset(ref, 0xCC, sizeof(ref));
                memcpy(ref + doff, src + soff, (size_t)n);
                r = Memcpy(buf + doff, src + soff, (UInt32)n);
                CHECK(r == buf + doff);
                CHECK(memcmp(buf, ref, 600) == 0);
            }
        }
    }

    /* Overlap: dest > src (forward would corrupt -> must copy backward). */
    for (i = 1; i <= 40; i++)
    {
        unsigned char a[200], b[200];
        int k;
        for (k = 0; k < 200; k++) { a[k] = (unsigned char)(k + 1); b[k] = (unsigned char)(k + 1); }
        memmove(b + i, b, 100);
        Memcpy(a + i, a, 100);
        CHECK(memcmp(a, b, 200) == 0);
    }
    /* Overlap: dest < src (forward copy is the safe direction). */
    for (i = 1; i <= 40; i++)
    {
        unsigned char a[200], b[200];
        int k;
        for (k = 0; k < 200; k++) { a[k] = (unsigned char)(k + 1); b[k] = (unsigned char)(k + 1); }
        memmove(b, b + i, 100);
        Memcpy(a, a + i, 100);
        CHECK(memcmp(a, b, 200) == 0);
    }
    /* dest == src : no-op. */
    {
        unsigned char a[50];
        int ok = 1;
        for (i = 0; i < 50; i++) { a[i] = (unsigned char)i; }
        Memcpy(a, a, 50);
        for (i = 0; i < 50; i++) { if (a[i] != (unsigned char)i) { ok = 0; } }
        CHECK(ok);
    }
}

static void test_memcpy_s(void)
{
    unsigned char d[32], s[32];
    printf("Memcpy_s...\n");
    memset(s, 0xAB, sizeof(s));

    memset(d, 0, sizeof(d));
    CHECK(Memcpy_s(d, 32, s, 10) == 0);
    CHECK(memcmp(d, s, 10) == 0);

    CHECK(Memcpy_s(d, 5, s, 10) != 0);      /* len > max -> error */
    CHECK(Memcpy_s(NULL, 32, s, 10) != 0);  /* null dst */
    CHECK(Memcpy_s(d, 32, NULL, 10) != 0);  /* null src */
}

static void test_memccpy(void)
{
    unsigned char d[32];
    unsigned char s[] = "hello world";
    void *r;
    printf("Memccpy...\n");

    memset(d, 0, sizeof(d));
    r = Memccpy(d, s, (UInt8)'l', 20);
    CHECK(r == d + 3);                 /* stops after first 'l' */
    CHECK(memcmp(d, "hel", 3) == 0);

    memset(d, 0, sizeof(d));
    r = Memccpy(d, s, (UInt8)'z', 11); /* token absent within len */
    CHECK(r == NULL);
    CHECK(memcmp(d, "hello world", 11) == 0);
}

static void test_memchr(void)
{
    unsigned char b[100];
    int i;
    printf("Memchr...\n");
    for (i = 0; i < 100; i++) { b[i] = (unsigned char)i; }

    CHECK(Memchr(b, 42, 100) == b + 42);
    CHECK(Memchr(b, 200, 100) == NULL);
    CHECK(Memchr(b, 0, 100) == b + 0);
    CHECK(Memchr(b, 99, 100) == b + 99);
    CHECK(Memchr(b, 5, 0) == NULL);
    CHECK(Memchr(b + 1, 42, 99) == b + 42); /* misaligned start */
}

static void test_memcmp(void)
{
    unsigned char a[64], b[64];
    int i;
    printf("Memcmp...\n");

    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    CHECK(Memcmp(a, b, 64) == 0);

    a[10] = 1;
    CHECK(Memcmp(a, b, 64) > 0);
    a[10] = 0; b[10] = 1;
    CHECK(Memcmp(a, b, 64) < 0);

    /* Sign correctness for high bytes (the Int8-truncation bug). */
    memset(a, 0, sizeof(a)); memset(b, 0, sizeof(b));
    a[0] = 0xFF;
    CHECK(Memcmp(a, b, 64) > 0);
    a[0] = 0x00; b[0] = 0xFF;
    CHECK(Memcmp(a, b, 64) < 0);

    /* Random buffers: sign must match libc memcmp. */
    for (i = 0; i < 500; i++)
    {
        unsigned char x[40], y[40];
        int k;
        for (k = 0; k < 40; k++) { x[k] = nextByteAZ(); y[k] = nextByteAZ(); }
        CHECK(sgn((int)Memcmp(x, y, 40)) == sgn(memcmp(x, y, 40)));
    }

    /* Misaligned sweep: all offsets x lengths, difference at the tail (full
       scan), sign compared against libc memcmp. Exercises the unaligned word
       path + byte refinement at every alignment. */
    {
        static unsigned char mx[160], my[160];
        int off, len, q;
        for (q = 0; q < 160; q++) { mx[q] = my[q] = (unsigned char)((q % 61) + 1); }
        for (off = 0; off < 8; off++)
        {
            for (len = 1; len <= 96; len++)
            {
                unsigned char *px = mx + off, *py = my + off;
                py[len - 1] = px[len - 1];                 /* equal -> 0 */
                CHECK(Memcmp(px, py, (UInt32)len) == 0);
                py[len - 1] = (unsigned char)(px[len - 1] ^ 0x80); /* differ at tail */
                CHECK(sgn((int)Memcmp(px, py, (UInt32)len)) == sgn(memcmp(px, py, (size_t)len)));
                py[len - 1] = px[len - 1];                 /* restore */
            }
        }
    }
}

static void test_memicmp(void)
{
    printf("Memicmp...\n");
    CHECK(Memicmp("Hello", "hELLO", 5) == 0);
    CHECK(Memicmp("ABC", "abc", 3) == 0);
    CHECK(Memicmp("abc", "abd", 3) < 0);
    CHECK(Memicmp("abd", "abc", 3) > 0);
    CHECK(Memicmp("Zoo", "zoo", 3) == 0);
}

static void test_memmem(void)
{
    char h[] = "the quick brown fox";
    UInt32 hl = (UInt32)strlen(h);
    static unsigned char big[600];
    static unsigned char nd[300];
    void *m;
    int i;
    printf("Memmem...\n");

    printf("  [a] short needles\n");
    CHECK(Memmem(h, hl, "quick", 5) == h + 4);
    CHECK(Memmem(h, hl, "fox", 3) == h + 16);
    CHECK(Memmem(h, hl, "cat", 3) == NULL);
    CHECK(Memmem(h, hl, "t", 1) == h + 0);   /* len 1 */
    CHECK(Memmem(h, hl, "th", 2) == h + 0);  /* len 2 */
    CHECK(Memmem(h, hl, "", 0) == h);         /* len 0 -> haystack */

    /* Long needle (> 256) -> Two-Way path (now uses project Memcmp). */
    printf("  [b] long needle present\n");
    for (i = 0; i < 600; i++) { big[i] = nextByteAZ(); }
    memcpy(nd, big + 137, 300);
    m = Memmem(big, 600, nd, 300);
    CHECK(m != NULL && memcmp(m, nd, 300) == 0);

    printf("  [c] long needle absent\n");
    nd[299] = 0x01; /* byte not present in 'A'..'Z' -> guaranteed absent */
    CHECK(Memmem(big, 600, nd, 300) == NULL);
    printf("  [d] memmem done\n");
}

static void test_memimem(void)
{
    char h[] = "The Quick Brown FOX";
    UInt32 hl = (UInt32)strlen(h);
    static unsigned char big[600];
    static unsigned char nd[300];
    void *m;
    int i;
    printf("Memimem...\n");

    CHECK(Memimem(h, hl, "QUICK", 5) == h + 4);
    CHECK(Memimem(h, hl, "quick", 5) == h + 4);
    CHECK(Memimem(h, hl, "fox", 3) == h + 16);
    CHECK(Memimem(h, hl, "CAT", 3) == NULL);
    CHECK(Memimem(h, hl, "t", 1) == h + 0);  /* len 1, 't' == 'T' */
    CHECK(Memimem(h, hl, "T", 1) == h + 0);
    CHECK(Memimem(h, hl, "TH", 2) == h + 0); /* len 2 case-insensitive */
    CHECK(Memimem(h, hl, "he", 2) == h + 1);

    /* Long needle (> 256), case-insensitive: build, then flip case of needle. */
    for (i = 0; i < 600; i++) { big[i] = nextByteAZ(); } /* 'A'..'Z' */
    for (i = 0; i < 300; i++)
    {
        unsigned char c = big[180 + i];
        nd[i] = (unsigned char)(c | 0x20); /* to lower case */
    }
    m = Memimem(big, 600, nd, 300);
    CHECK(m != NULL && Memicmp(m, nd, 300) == 0);

    nd[299] = (unsigned char)'0'; /* digit: not a letter -> no case-fold match */
    CHECK(Memimem(big, 600, nd, 300) == NULL);
}

static void test_setmem(void)
{
    unsigned char b[100];
    int i, ok = 1;
    printf("Setmem...\n");
    memset(b, 0xCC, sizeof(b));
    Setmem(b + 3, 90, 0x5A);
    for (i = 0; i < 3; i++)  { if (b[i] != 0xCC) { ok = 0; } }
    for (i = 3; i < 93; i++) { if (b[i] != 0x5A) { ok = 0; } }
    for (i = 93; i < 100; i++){ if (b[i] != 0xCC) { ok = 0; } }
    CHECK(ok);

    /* Alignment x length sweep vs a byte-reference fill: validates the
       head / aligned-body / tail path and the sub-word cases, and checks for
       any overrun/underrun across the whole buffer. */
    {
        static unsigned char sb[192], ref[192];
        int off, len, q;
        for (off = 0; off < 8; off++)
        {
            for (len = 0; len <= 130; len++)
            {
                for (q = 0; q < 192; q++) { sb[q] = 0x11; ref[q] = 0x11; }
                Setmem(sb + off, (UInt32)len, 0xC7);
                for (q = 0; q < len; q++) { ref[off + q] = 0xC7; }
                CHECK(memcmp(sb, ref, 192) == 0);
            }
        }
    }
}

static void test_setmem_s(void)
{
    unsigned char b[160];
    unsigned char tok2[2] = { 0xAA, 0xBB };
    unsigned char tok3[3] = { 1, 2, 3 };
    unsigned char tok1[1] = { 0x7E };
    int i, n, ok;
    printf("Setmem_s...\n");

    /* token len 2 (divides the word) */
    memset(b, 0, sizeof(b));
    Setmem_s(b, 50, tok2, 2);
    ok = 1;
    for (i = 0; i < 50; i++)  { if (b[i] != tok2[i % 2]) { ok = 0; } }
    for (i = 50; i < 160; i++){ if (b[i] != 0) { ok = 0; } } /* no overrun */
    CHECK(ok);

    /* token len 3 (does NOT divide the word) -> exponential-doubling path */
    memset(b, 0, sizeof(b));
    Setmem_s(b, 70, tok3, 3);
    ok = 1;
    for (i = 0; i < 70; i++)  { if (b[i] != tok3[i % 3]) { ok = 0; } }
    for (i = 70; i < 160; i++){ if (b[i] != 0) { ok = 0; } }
    CHECK(ok);

    /* unaligned destination + token len 3 */
    memset(b, 0, sizeof(b));
    Setmem_s(b + 1, 70, tok3, 3);
    ok = 1;
    for (i = 0; i < 70; i++) { if (b[1 + i] != tok3[i % 3]) { ok = 0; } }
    CHECK(ok);

    /* token len 1 -> delegates to Setmem */
    memset(b, 0, sizeof(b));
    Setmem_s(b, 40, tok1, 1);
    ok = 1;
    for (i = 0; i < 40; i++) { if (b[i] != 0x7E) { ok = 0; } }
    CHECK(ok);

    /* small lengths sweep (exercises tail without full doubling) */
    for (n = 1; n <= 12; n++)
    {
        ok = 1;
        memset(b, 0, sizeof(b));
        Setmem_s(b, (UInt32)n, tok3, 3);
        for (i = 0; i < n; i++)   { if (b[i] != tok3[i % 3]) { ok = 0; } }
        for (i = n; i < 160; i++) { if (b[i] != 0) { ok = 0; } }
        CHECK(ok);
    }
}

static void test_setmemtype(void)
{
    Int32 arr[10];
    UInt8 b8[10];
    int i, ok;
    printf("SetmemType...\n");

    Setmem_Int32(arr, 10, 0x11223344);
    ok = 1;
    for (i = 0; i < 10; i++) { if (arr[i] != 0x11223344) { ok = 0; } }
    CHECK(ok);

    Setmem_UInt8(b8, 10, 0xEE);
    ok = 1;
    for (i = 0; i < 10; i++) { if (b8[i] != 0xEE) { ok = 0; } }
    CHECK(ok);
}

static void test_strlen(void)
{
    static char big[1000];
    printf("Strlen...\n");
    CHECK(Strlen("") == 0);
    CHECK(Strlen("a") == 1);
    CHECK(Strlen("hello") == 5);
    memset(big, 'x', 999);
    big[999] = 0;
    CHECK(Strlen(big) == 999);
}

static void test_strchr(void)
{
    char s[] = "hello world";
    printf("Strchr...\n");
    CHECK(Strchr(s, (UInt8)'o') == s + 4);
    CHECK(Strchr(s, (UInt8)'h') == s + 0);
    CHECK(Strchr(s, (UInt8)'d') == s + 10);
    CHECK(Strchr(s, (UInt8)'z') == NULL);
    CHECK(Strchr(s, (UInt8)'\0') == s + 11); /* terminator is matchable */
    CHECK(Strchr(NULL, (UInt8)'a') == NULL);
}

static void test_strcat(void)
{
    char d[50];
    printf("Strcat...\n");
    strcpy(d, "foo"); Strcat(d, "bar");  CHECK(strcmp(d, "foobar") == 0);
    strcpy(d, "");    Strcat(d, "x");    CHECK(strcmp(d, "x") == 0);
    strcpy(d, "abc"); Strcat(d, "");     CHECK(strcmp(d, "abc") == 0);
}

static void test_strcat_s(void)
{
    char d[10];
    char e[8];
    printf("Strcat_s...\n");

    strcpy(d, "foo");
    CHECK(Strcat_s(d, 10, "bar") == 0);
    CHECK(strcmp(d, "foobar") == 0);

    /* overflow: "foo"(3) + "toolong"(7)+NUL = 11 > 8 -> reject, unchanged */
    strcpy(e, "foo");
    CHECK(Strcat_s(e, 8, "toolong") != 0);
    CHECK(strcmp(e, "foo") == 0);

    /* empty source -> success, unchanged */
    strcpy(d, "ab");
    CHECK(Strcat_s(d, 10, "") == 0);
    CHECK(strcmp(d, "ab") == 0);

    CHECK(Strcat_s(NULL, 10, "x") != 0);
}

static void test_strcmp(void)
{
    char hi[2]; char lo[2];
    printf("Strcmp...\n");
    CHECK(Strcmp("", "") == 0);
    CHECK(Strcmp("abc", "abc") == 0);
    CHECK(sgn(Strcmp("abc", "abd")) == -1);
    CHECK(sgn(Strcmp("abd", "abc")) == 1);
    CHECK(sgn(Strcmp("ab", "abc")) == -1);   /* shorter prefix < longer */
    CHECK(sgn(Strcmp("abc", "ab")) == 1);
    /* unsigned-char comparison: 0x80 must compare greater than 'a' */
    hi[0] = (char)0x80; hi[1] = 0;
    lo[0] = 'a';        lo[1] = 0;
    CHECK(Strcmp(hi, lo) > 0);
}

static void test_strncmp(void)
{
    printf("Strncmp...\n");
    CHECK(Strncmp("abc", "abd", 2) == 0);        /* first 2 equal */
    CHECK(sgn(Strncmp("abc", "abd", 3)) == -1);
    CHECK(Strncmp("abc", "abx", 0) == 0);        /* count 0 -> equal */
    CHECK(Strncmp("abc", "abc", 10) == 0);       /* count past NUL */
    CHECK(sgn(Strncmp("ab", "abc", 3)) == -1);   /* terminator stops */
}

static void test_strcpy(void)
{
    char d[16];
    printf("Strcpy...\n");
    CHECK(Strcpy(d, "hello") == d);
    CHECK(strcmp(d, "hello") == 0);
    Strcpy(d, "");
    CHECK(d[0] == 0);
}

static void test_strncpy(void)
{
    char d[8];
    printf("Strncpy...\n");
    /* src shorter than count -> copy + NUL-pad the remainder */
    memset(d, '#', sizeof(d));
    CHECK(Strncpy(d, "ab", 5) == d);
    CHECK(d[0] == 'a' && d[1] == 'b' && d[2] == 0 && d[3] == 0 && d[4] == 0);
    CHECK(d[5] == '#');                       /* bytes beyond count untouched */
    /* src longer than count -> exactly count bytes, NOT NUL-terminated */
    memset(d, '#', sizeof(d));
    Strncpy(d, "abcdef", 3);
    CHECK(d[0] == 'a' && d[1] == 'b' && d[2] == 'c' && d[3] == '#');
    CHECK(Strncpy(d, "x", 0) == d);           /* count 0 -> nothing written */
}

static void test_strstr(void)
{
    char h[] = "hello world";
    printf("Strstr...\n");
    CHECK(Strstr(h, "world") == h + 6);
    CHECK(Strstr(h, "hello") == h + 0);
    CHECK(Strstr(h, "o w")   == h + 4);
    CHECK(Strstr(h, "xyz")   == NULL);
    CHECK(Strstr(h, "")      == h);           /* empty needle -> haystack */
    CHECK(Strstr(h, "worldx") == NULL);       /* needle longer than tail */
    CHECK(Strstr(NULL, "a")  == NULL);
}

/* ---------------------------------------------------------------------------
 * DinMem (Class_DinMem) -- OOPCpure bitmap allocator KATs.
 * ExecManagerClass links against LinuxTimeStamp(); the harness supplies a stub.
 * ------------------------------------------------------------------------- */
uint32_t LinuxTimeStamp(void)
{
    return 0;
}

static void test_dinmem(void)
{
    static UInt8       region[4096];
    static DinMemClass mgr;
    DinMemClass *      m;
    THeaderAllocStruct       hdr;
    UInt32             total = 0, used = 0, freeB = 0;
    void *             a;
    void *             b;
    void *             c;
    void *             d;
    int                i;
    int                ok;

    printf("DinMem...\n");
    m = CALL_CREATE(DinMem, &mgr, region, sizeof(region));
    CHECK(m == &mgr);
    if (m == NULL)
    {
        return;
    }

    /* geometry: total is data-only (< region), fully free at start */
    DinMem_MemoryInfo(m, &total, &used, &freeB);
    CHECK(total > 0 && total < sizeof(region));
    CHECK(used == 0);
    CHECK(freeB == total);

    /* basic alloc / write / free */
    a = DinMem_Alloc(m, 100);
    CHECK(a != NULL);
    if (a)
    {
        memset(a, 0xA5, 100);
        CHECK(((UInt8 *)a)[0] == 0xA5 && ((UInt8 *)a)[99] == 0xA5);
    }
    DinMem_MemoryInfo(m, &total, &used, &freeB);
    CHECK(used >= 100u);
    CHECK(DinMem_Free(m, a) == true);
    DinMem_MemoryInfo(m, &total, &used, &freeB);
    CHECK(used == 0);

    /* many allocs must not overlap: unique fill per block, verify all intact */
    {
        void *p[8];
        int   n;
        for (n = 0; n < 8; n++)
        {
            p[n] = DinMem_Alloc(m, 50);
            CHECK(p[n] != NULL);
            if (p[n])
            {
                memset(p[n], (UInt8)(0x10 + n), 50);
            }
        }
        ok = 1;
        for (n = 0; n < 8; n++)
        {
            int j;
            if (!p[n])
            {
                ok = 0;
                continue;
            }
            for (j = 0; j < 50; j++)
            {
                if (((UInt8 *)p[n])[j] != (UInt8)(0x10 + n))
                {
                    ok = 0;
                }
            }
        }
        CHECK(ok);   /* no cross-block corruption -> blocks are disjoint */
        for (n = 0; n < 8; n++)
        {
            if (p[n])
            {
                CHECK(DinMem_Free(m, p[n]) == true);
            }
        }
    }

    /* owner lookup + header tag */
    b = DinMem_Alloc(m, 20);
    CHECK(b != NULL);
    CHECK(DinMem_Owner(b, &hdr) == m);
    CHECK(hdr.numPages >= 1);
    CHECK((UInt8)(hdr.pageType & DINMEM_ORIGIN_MASK) == DINMEM_ORIGIN_ALLOC);

    /* free rejects: NULL, non-start pointer, double-free (use-after-free) */
    CHECK(DinMem_Free(m, NULL) == false);
    CHECK(DinMem_Free(m, (UInt8 *)b + 1) == false);  /* not a block start */
    CHECK(DinMem_Free(m, b) == true);
    CHECK(DinMem_Free(m, b) == false);               /* double-free rejected */
    CHECK(DinMem_Owner(b, &hdr) == NULL);            /* header invalidated */

    /* realloc: in-place shrink returns same; grow preserves contents */
    c = DinMem_Alloc(m, 16);
    CHECK(c != NULL);
    if (c)
    {
        for (i = 0; i < 16; i++)
        {
            ((UInt8 *)c)[i] = (UInt8)i;
        }
    }
    CHECK(DinMem_Realloc(m, c, 8) == c);             /* fits in place */
    d = DinMem_Realloc(m, c, 400);                   /* must grow (new run) */
    CHECK(d != NULL);
    ok = 1;
    if (d)
    {
        for (i = 0; i < 16; i++)
        {
            if (((UInt8 *)d)[i] != (UInt8)i)
            {
                ok = 0;
            }
        }
    }
    CHECK(ok);                                        /* contents preserved */
    CHECK(DinMem_Realloc(m, NULL, 32) != NULL);      /* realloc(NULL)==alloc */
    CHECK(DinMem_Free(m, d) == true);

    /* fragmentation: A B C ; free B ; a same-size alloc reuses B's hole */
    {
        void *       blockA;
        void *       blockB;
        void *       blockC;
        void *       hole;
        THeaderAllocStruct hB;
        THeaderAllocStruct hHole;
        blockA = DinMem_Alloc(m, 40);
        blockB = DinMem_Alloc(m, 40);
        blockC = DinMem_Alloc(m, 40);
        CHECK(blockA && blockB && blockC);
        CHECK(DinMem_Owner(blockB, &hB) == m);
        CHECK(DinMem_Free(m, blockB) == true);
        hole = DinMem_Alloc(m, 40);
        CHECK(hole != NULL);
        CHECK(DinMem_Owner(hole, &hHole) == m);
        CHECK(hHole.startPage == hB.startPage);       /* reused the freed hole */
        DinMem_Free(m, blockA);
        DinMem_Free(m, blockC);
        DinMem_Free(m, hole);
    }

    /* exhaustion: fill up, confirm graceful NULL; region reset via Destroy */
    {
        void *big;
        int   count = 0;
        while ((big = DinMem_Alloc(m, 200)) != NULL)
        {
            count++;
        }
        CHECK(count > 0);
    }

    /* regression: even-return-address invariant with an ODD-sized bitmap.
       A 130-byte region gives ctrlBytes=1 (odd); without the even-align pad the
       data region -- and every user pointer -- would be odd, and the owner
       lookup's odd-reject guard would then wrongly reject valid blocks (Free/
       realloc leaked). Create pads pageBuffer to an even address, so pointers
       stay EVEN and the guard correctly rejects genuinely-odd pointers. */
    {
        static UInt16      oddBack[65];                 /* 130 B, even-aligned  */
        static DinMemClass oddMgr;
        UInt8 *            oddRegion = (UInt8 *)oddBack;
        DinMemClass *      om;
        void *             op;
        UInt32             ot = 0, ou = 0, of = 0;

        om = CALL_CREATE(DinMem, &oddMgr, oddRegion, 130u);
        CHECK(om == &oddMgr);
        op = DinMem_Alloc(om, 8);
        CHECK(op != NULL);
        CHECK(((WordPtr)op & 1U) == 0U);                /* invariant: address is EVEN */
        CHECK(DinMem_Owner(op, NULL) == om);            /* owner accepts the block   */
        CHECK(DinMem_Free(om, (UInt8 *)op + 1) == false); /* odd pointer rejected     */
        CHECK(DinMem_Free(om, op) == true);             /* Free reclaims (no leak)   */
        DinMem_MemoryInfo(om, &ot, &ou, &of);
        CHECK(ou == 0);                                 /* fully reclaimed           */
        DinMem_Destroy(om);
    }

    /* CERTIFICATION: even-return-address invariant across MANY region geometries
       (odd AND even ctrlBytes) and allocation sizes. Every user pointer returned
       by Alloc MUST be even; the odd-pointer guard MUST reject odd inputs; every
       Free MUST fully reclaim (used back to 0). One assertion covers the sweep. */
    {
        static UInt16      certBack[360];       /* 720 B backing, even-aligned */
        static DinMemClass cm;
        UInt8 *            certRegion = (UInt8 *)certBack;
        UInt32             rlen;
        UInt32             ct = 0, cu = 0, cf = 0;
        int                ok = 1;
        int                oddGeom = 0;
        int                nAlloc = 0;
        int                i;

        for (rlen = 140u; rlen <= 720u; rlen++)
        {
            DinMemClass * c = CALL_CREATE(DinMem, &cm, certRegion, rlen);
            void *        b[6];

            if (c == NULL)
            {
                continue;
            }
            if ((c->numCtrlBytes & 1U) != 0U)
            {
                oddGeom++;
            }
            for (i = 0; i < 6; i++)
            {
                b[i] = DinMem_Alloc(c, (UInt32)(1 + i * 7));
                if (b[i] != NULL)
                {
                    nAlloc++;
                    if (((WordPtr)b[i] & 1U) != 0U)
                    {
                        ok = 0;                 /* odd user pointer -> invariant broken */
                    }
                    if (DinMem_Free(c, (UInt8 *)b[i] + 1) != false)
                    {
                        ok = 0;                 /* odd pointer must be rejected */
                    }
                }
            }
            for (i = 0; i < 6; i++)
            {
                if ((b[i] != NULL) && (DinMem_Free(c, b[i]) != true))
                {
                    ok = 0;                     /* Free must reclaim */
                }
            }
            DinMem_MemoryInfo(c, &ct, &cu, &cf);
            if (cu != 0u)
            {
                ok = 0;                         /* no leak */
            }
            DinMem_Destroy(c);
        }
        CHECK(ok);                              /* every ptr even + guard + reclaim */
        CHECK(oddGeom > 0);                     /* sweep really hit odd ctrlBytes  */
        CHECK(nAlloc > 100);                    /* sweep really allocated a lot    */
    }

    /* TBlockAllocStruct growable-buffer layer (VND builder API, OOPCpure form). */
    {
        static UInt8       bldRegion[2048];
        static DinMemClass bldMgr;
        DinMemClass *      bm;
        TBlockAllocStruct        cb;                 /* caller-owned block struct */
        TBlockAllocStruct *      pb;
        TBlockAllocStruct *      ab;
        UInt32             bt = 0, bu = 0, bf = 0;

        bm = CALL_CREATE(DinMem, &bldMgr, bldRegion, sizeof(bldRegion));
        CHECK(bm == &bldMgr);

        /* DataAlloc appends incrementally into a caller-owned block */
        memset(&cb, 0, sizeof(cb));
        cb.control = MEMORY_HEAP;              /* caller-owned struct */
        pb = &cb;
        CHECK(DinMem_DataAlloc(bm, &pb, "ABCD", 4) == &cb);
        CHECK(DinMem_DataAlloc(bm, &pb, "EFGH", 4) == &cb);
        CHECK(cb.dataLength == 8);
        CHECK((cb.data != NULL) && (memcmp(cb.data, "ABCDEFGH", 8) == 0));

        /* SetData resets the content */
        DinMem_SetData(&cb, "XY", 2);
        CHECK((cb.dataLength == 2) && (memcmp(cb.data, "XY", 2) == 0));

        /* FreeBlock reclaims data; caller-owned struct is cleared */
        CHECK(DinMem_FreeBlock(&cb) == true);
        CHECK(cb.data == NULL);

        /* BlockAlloc(NULL) allocates the block struct itself (MEMORY_ALLOC) */
        ab = DinMem_BlockAlloc(bm, NULL, 32);
        CHECK(ab != NULL);
        CHECK((UInt8)(ab->control & MEMORY_CONTROL) == MEMORY_ALLOC);
        CHECK(DinMem_AddData(ab, "hello", 5) != NULL);
        CHECK((ab->dataLength == 5) && (memcmp(ab->data, "hello", 5) == 0));
        CHECK(DinMem_FreeBlock(ab) == true);   /* frees data + block struct */

        DinMem_MemoryInfo(bm, &bt, &bu, &bf);
        CHECK(bu == 0);                         /* builder layer left no leak */
        DinMem_Destroy(bm);
    }

    DinMem_Destroy(m);
    CHECK(DinMem_Alloc(m, 8) == NULL);               /* dead manager -> ASSEST */
}

/* ==================================================================== */
/*  Sort + Search KAT (converted VNDBS QuickSort / BinarySearch)         */
/* ==================================================================== */

/* Rule 18 heap for Class_QuickSort.c's pivot scratch: a LibVnd Class_DinMem
   arena. Lazy-created so it is ready whenever QuickSort_Sort() first allocates,
   regardless of test ordering. Defined here; Class_QuickSort.c references the
   two wrappers through oopc_qsort_heap_bind.h (force-included there only). */
static DinMemClass   g_qsArena;
static UInt8         g_qsArenaRegion[1024];
static DinMemClass * g_qsArenaMgr = NULL;

void * KatHeapAlloc(unsigned long numBytes)
{
    if (g_qsArenaMgr == NULL)
    {
        g_qsArenaMgr = CALL_CREATE(DinMem, &g_qsArena,
                                   g_qsArenaRegion, sizeof(g_qsArenaRegion));
    }
    if (g_qsArenaMgr == NULL)
    {
        return NULL;
    }
    return DinMem_Alloc(g_qsArenaMgr, (UInt16)numBytes);
}

void KatHeapFree(void * ptr)
{
    if ((g_qsArenaMgr != NULL) && (ptr != NULL))
    {
        DinMem_Free(g_qsArenaMgr, ptr);
    }
}

/* Fixed-width record: 2-byte key at offset 0, followed by a payload tag. */
DECLARE_STRUCT(TSortRecord)
    UInt16 key;
    UInt8  tag;
END_STRUCT(TSortRecord)

/* QuickSort compare: <0 if target sorts before source (ascending by key). */
static Int8 katSortCompare(struct QuickSortClass * quickSort,
                           const void * targetData, const void * sourceData)
{
    UInt16 keyTarget;
    UInt16 keySource;

    keyTarget = *(const UInt16 *)((const UInt8 *)targetData + quickSort->keyOffset);
    keySource = *(const UInt16 *)((const UInt8 *)sourceData + quickSort->keyOffset);

    if (keyTarget < keySource)
    {
        return -1;
    }
    if (keyTarget > keySource)
    {
        return 1;
    }
    return 0;
}

/* QuickSort swap: exchange regSize bytes in place (interface passes const). */
static void katSortSwap(struct QuickSortClass * quickSort,
                        const void * targetData, const void * sourceData)
{
    UInt8 * ptrTarget = (UInt8 *)targetData;
    UInt8 * ptrSource = (UInt8 *)sourceData;
    UInt16  indexByte;

    for (indexByte = 0U; indexByte < quickSort->regSize; indexByte++)
    {
        UInt8 tmp          = ptrTarget[indexByte];
        ptrTarget[indexByte] = ptrSource[indexByte];
        ptrSource[indexByte] = tmp;
    }
}

/* BinarySearch compare: sign(record[indexTarget].key - keyValue). */
static Int8 katSearchCompare(struct BinarySearchClass * binarySearch,
                             UInt32 indexTarget)
{
    const UInt8 * record;
    UInt16        keyRecord;
    UInt16        keySearch;

    record    = (const UInt8 *)binarySearch->dataTable
                + (indexTarget * binarySearch->regSize) + binarySearch->keyOffset;
    keyRecord = *(const UInt16 *)record;
    keySearch = *(const UInt16 *)binarySearch->keyValue;

    if (keyRecord < keySearch)
    {
        return -1;
    }
    if (keyRecord > keySearch)
    {
        return 1;
    }
    return 0;
}

static void test_sortsearch(void)
{
    /* Unsorted table with a deterministic shuffle of distinct keys. */
    static const UInt16 seedKeys[] =
        { 42, 7, 99, 3, 56, 1, 88, 23, 64, 12, 77, 30, 5, 70, 19, 45 };
    enum { NUM_REC = (int)(sizeof(seedKeys) / sizeof(seedKeys[0])) };

    TSortRecordStruct     table[NUM_REC];
    QuickSortClass  quickSort;
    QuickSortClass *qs;
    BinarySearchClass binarySearch;
    BinarySearchClass *bs;
    int             indexRecord;
    Int8            sorted;

    printf("SortSearch...\n");

    for (indexRecord = 0; indexRecord < NUM_REC; indexRecord++)
    {
        table[indexRecord].key = seedKeys[indexRecord];
        table[indexRecord].tag = (UInt8)indexRecord;   /* provenance witness */
    }

    /* ---- QuickSort: sort in place, ascending by key -------------------- */
    qs = CALL_CREATE(QuickSort, &quickSort,
                     /*keySize*/  2, /*keyOffset*/ 0,
                     /*regSize*/  (UInt16)sizeof(TSortRecordStruct),
                     /*regOccurr*/(UInt32)NUM_REC,
                     /* 2026-12-06 (3c5ec3ce): API de 2026-10-02 -- `dataTable`
                      * passou a ser a tabela de INDICES (SortDataTable); a
                      * tabela de REGISTROS que Sort() ordena e `dataValues`. */
                     /*dataTable*/ NULL, /*dataValues*/ table,
                     katSortCompare, katSortSwap);
    CHECK(qs != NULL);

    sorted = QuickSort_Sort(qs);
    CHECK(sorted == 1);                                 /* sort-and-verify OK */

    /* the arena binding was actually exercised (pivot scratch alloc'd/freed) */
    CHECK(g_qsArenaMgr != NULL);

    /* strictly ascending, and every original record still present (tags) */
    {
        int tagsSeen = 0;
        for (indexRecord = 0; indexRecord < NUM_REC; indexRecord++)
        {
            if (indexRecord > 0)
            {
                CHECK(table[indexRecord - 1].key < table[indexRecord].key);
            }
            tagsSeen |= (1 << table[indexRecord].tag);
        }
        CHECK(tagsSeen == ((1 << NUM_REC) - 1));        /* no record lost/dup */
    }

    QuickSort_Destroy(qs);

    /* ---- BinarySearch over the now-ordered table ---------------------- */
    bs = CALL_CREATE(BinarySearch, &binarySearch,
                     /*keySize*/  2, /*keyOffset*/ 0,
                     /*regSize*/  (UInt16)sizeof(TSortRecordStruct),
                     /*regOccurr*/(UInt16)NUM_REC,
                     table, katSearchCompare);
    CHECK(bs != NULL);

    /* every present key is found at its true index */
    for (indexRecord = 0; indexRecord < NUM_REC; indexRecord++)
    {
        Int32  keyMiddle = -1;
        UInt16 keyValue  = table[indexRecord].key;
        Int32  found     = BinarySearch_Search(bs, &keyMiddle, &keyValue);
        CHECK(found == 1);
        CHECK(keyMiddle == indexRecord);
    }

    /* absent keys: below-min, above-max and an interior gap all miss */
    {
        Int32  keyMiddle;
        UInt16 keyAbsent;

        keyAbsent = 0;                 /* below the minimum (min is 1) */
        CHECK(BinarySearch_Search(bs, &keyMiddle, &keyAbsent) == 0);

        keyAbsent = 1000;              /* above the maximum */
        CHECK(BinarySearch_Search(bs, &keyMiddle, &keyAbsent) == 0);

        keyAbsent = 8;                 /* interior gap (7 and 12 present, 8 not) */
        CHECK(BinarySearch_Search(bs, &keyMiddle, &keyAbsent) == 0);
    }

    /* invalid-arg / dead-object guards */
    {
        Int32 keyMiddle;
        CHECK(BinarySearch_Search(bs, NULL, &table[0].key) == -1);
        BinarySearch_Destroy(bs);
        CHECK(BinarySearch_Search(bs, &keyMiddle, &table[0].key) == -1);
    }

    /* ---- regression sweep: degenerate arrangements that stress the Hoare
     *      signed-index boundary (indexRight -> keyLeft-1). Each is sorted and
     *      re-verified ascending; the first-element key is then found by search. */
    {
        int indexCase;
        for (indexCase = 0; indexCase < 4; indexCase++)
        {
            TSortRecordStruct sweep[NUM_REC];
            int         indexFill;

            for (indexFill = 0; indexFill < NUM_REC; indexFill++)
            {
                UInt16 key;
                switch (indexCase)
                {
                    case 0:  key = (UInt16)(NUM_REC - indexFill); break; /* reverse */
                    case 1:  key = (UInt16)(indexFill + 1);       break; /* sorted  */
                    case 2:  key = 7;                             break; /* all equal */
                    default: key = (UInt16)((indexFill * 5 + 1) % 17); break; /* dups */
                }
                sweep[indexFill].key = key;
                sweep[indexFill].tag = (UInt8)indexFill;
            }

            qs = CALL_CREATE(QuickSort, &quickSort, 2, 0,
                             (UInt16)sizeof(TSortRecordStruct), (UInt32)NUM_REC,
                             /*dataTable*/ NULL, /*dataValues*/ sweep,
                             katSortCompare, katSortSwap);
            CHECK(qs != NULL);
            CHECK(QuickSort_Sort(qs) == 1);
            for (indexFill = 1; indexFill < NUM_REC; indexFill++)
            {
                CHECK(sweep[indexFill - 1].key <= sweep[indexFill].key);
            }
            QuickSort_Destroy(qs);

            bs = CALL_CREATE(BinarySearch, &binarySearch, 2, 0,
                             (UInt16)sizeof(TSortRecordStruct), (UInt16)NUM_REC,
                             sweep, katSearchCompare);
            CHECK(bs != NULL);
            {
                Int32  keyMiddle = -1;
                UInt16 keyValue  = sweep[0].key;   /* present key -> must be found */
                CHECK(BinarySearch_Search(bs, &keyMiddle, &keyValue) == 1);
            }
            BinarySearch_Destroy(bs);
        }
    }

    /* the arena is balanced: QuickSort freed its scratch, no leak */
    if (g_qsArenaMgr != NULL)
    {
        UInt32 total, used, freeBytes;
        DinMem_MemoryInfo(g_qsArenaMgr, &total, &used, &freeBytes);
        CHECK(used == 0);
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0); /* unbuffered: survive a crash mid-test */
    printf("== LibVnd KAT harness ==\n");
    test_memcpy();
    test_memcpy_s();
    test_memccpy();
    test_memchr();
    test_memcmp();
    test_memicmp();
    test_memmem();
    test_memimem();
    test_setmem();
    test_setmem_s();
    test_setmemtype();
    test_strlen();
    test_strchr();
    test_strcat();
    test_strcat_s();
    test_strcmp();
    test_strncmp();
    test_strcpy();
    test_strncpy();
    test_strstr();
    test_dinmem();
    test_sortsearch();
    printf("\n== RESULT: %d passed, %d failed ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
