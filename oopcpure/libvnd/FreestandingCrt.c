//------------------------------------------------------------------------------
/**
 * \file FreestandingCrt.c
 * \brief Optional freestanding CRT shim.
 *
 * On targets without a C runtime the COMPILER may still emit implicit calls to
 * memcpy / memmove / memset / memcmp (loop-idiom recognition, aggregate copies,
 * etc.), even when your code never calls them by name. At /O2 MSVC lowers the
 * residual byte loops inside Setmem into a call to the external symbol `memset`.
 * This file satisfies those emitted symbols, keeping the binary self-contained.
 *
 * OPT-IN: compile this file ONLY for no-CRT / freestanding builds, guarded by
 *   -DOOPC_PROVIDE_CRT_SYMBOLS
 * Do NOT link it into a hosted build that already provides the CRT, or the
 * linker will report duplicate symbols.
 *
 * Freestanding toolchain note (GCC/Clang): also pass -ffreestanding -fno-builtin
 * so these definitions are not themselves rewritten into self-calls.
 */

/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#if defined(OOPC_PROVIDE_CRT_SYMBOLS)

#include <stddef.h>          /* size_t (freestanding header) */
#include "DataTypeLib.h"
#include "Memcpy.h"
#include "Memcmp.h"
#include "Strlen.h"
#include "Strcmp.h"
#include "Strncmp.h"
#include "Strcpy.h"
#include "Strncpy.h"
#include "Strstr.h"

/* DataTypeLib.h defines memset as a macro (-> Setmem). Undo the standard names
   so the definitions below declare the real linkable symbols. (The str* names
   are undef'd defensively in case a future DataTypeLib maps them too.) */
#undef memset
#undef memcpy
#undef memmove
#undef memcmp
#undef strlen
#undef strcmp
#undef strncmp
#undef strcpy
#undef strncpy
#undef strstr

/* MSVC treats these as intrinsics and rejects a definition (C2169) unless told
   to emit them as real functions. */
#if defined(_MSC_VER)
#pragma function(memset, memcpy, memmove, memcmp)
#endif

__EXTERN_C

/*
 * memset MUST be standalone and MUST NOT call Setmem: the optimizer lowers
 * Setmem's own residual byte loops into `memset`, so a memset that routed back
 * to Setmem would recurse forever. Writing through a volatile pointer also
 * prevents THIS loop from being rewritten into a self-call on any compiler or
 * optimization level. (Only small residual fills reach here; Setmem's fast
 * word-at-a-time path is unaffected. Perf tuning is deferred to the benchmark
 * stage.)
 */
void * memset(void * dest, int value, size_t count)
{
    volatile unsigned char * pByte = (volatile unsigned char *)dest;
    while (count--)
    {
        *pByte++ = (unsigned char)value;
    }
    return dest;
}

/* Memcpy/Memcmp are not lowered into libc self-calls, so these safely route to
   the library's own primitives. Memcpy is memmove-safe (handles overlap). */
void * memcpy(void * dest, const void * src, size_t count)
{
    return Memcpy(dest, (void *)src, (UInt32)count);
}

void * memmove(void * dest, const void * src, size_t count)
{
    return Memcpy(dest, (void *)src, (UInt32)count);
}

int memcmp(const void * lhs, const void * rhs, size_t count)
{
    return (int)Memcmp((void *)lhs, (void *)rhs, (UInt32)count);
}

/* String primitives: route the standard CRT symbols to the library's own Str*
   implementations so a freestanding build handles ALL string work with LibVnd.
   These are not lowered into libc self-calls (build -fno-builtin), so routing is
   safe. */
size_t strlen(const char * s)
{
    return (size_t)Strlen((char *)s);
}

int strcmp(const char * lhs, const char * rhs)
{
    return (int)Strcmp((char *)lhs, (char *)rhs);
}

int strncmp(const char * lhs, const char * rhs, size_t count)
{
    return (int)Strncmp((char *)lhs, (char *)rhs, (UInt32)count);
}

char * strcpy(char * dest, const char * src)
{
    return Strcpy(dest, (char *)src);
}

char * strncpy(char * dest, const char * src, size_t count)
{
    return Strncpy(dest, (char *)src, (UInt32)count);
}

char * strstr(const char * haystack, const char * needle)
{
    return Strstr((char *)haystack, (char *)needle);
}

__EXTERN_C_END

#endif /* OOPC_PROVIDE_CRT_SYMBOLS */
