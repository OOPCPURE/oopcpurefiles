/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memimem.h"
#include "Memicmp.h"
#include "Setmem.h"

/* Case-insensitive search: canonicalize each byte to lower case and compare
   with the case-insensitive Memicmp. These MUST be defined BEFORE including
   strtwoway.h, which otherwise falls back to identity CANON_ELEMENT and the
   libc memcmp (turning the len-1/2 fast paths and the >256 Two-Way path back
   into case-sensitive matching and re-introducing a libc dependency).

   CANON_ELEMENT is backed by an inline function (not a bare macro): it is
   applied to expressions WITH side effects, e.g. CANON_ELEMENT(*++p), so the
   argument must be evaluated exactly once. */
static inline UChar CanonLower(UChar characterByte)
{
    return (UChar)((characterByte >= 'A' && characterByte <= 'Z')
                   ? (characterByte | 0x20) : characterByte);
}
#define CANON_ELEMENT(c)    CanonLower((UChar)(c))
#define CMP_FUNC(p1, p2, l) Memicmp((p1), (p2), (UInt32)(l))
#include "strtwoway.h"

//-------------------------------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

void* Memimem(void* hayStackMemory, UInt32 hayStackMemoryLength, void* needleMemory, UInt32 needleMemoryLength)
{
    UChar* hayStackMemoryUChar = (UChar*)hayStackMemory;
    UChar* needleMemoryUChar = (UChar*)needleMemory;
    UChar* endMemory;
    UInt32 needleMemoryWindow, hayStackMemoryWindow;
    UInt8 shift[MEM_SHIFT_LENGTH];
    UInt32  shiftHashSearch, shiftHashPosition;
    UInt32  topNeedleMemoryLength;
    UInt32  offset;
    UInt32  indexShift;

    if (needleMemoryLength == 0)
    {
        return RETURN_TYPE_VOID(hayStackMemoryUChar);
    }

    /* FAST-PATH: single-byte needle, with the conversion inlined */
    if (needleMemoryLength == 1)
    {
        UChar target = CANON_ELEMENT(needleMemoryUChar[0]);
        for (UInt32 i = 0; i < hayStackMemoryLength; i++)
        {
            if (CANON_ELEMENT(hayStackMemoryUChar[i]) == target)
            {
                return RETURN_TYPE_VOID(hayStackMemoryUChar + i);
            }
        }
        return RETURN_TYPE_VOID(NULL);
    }

    /* Ensure hayStackMemory length is >= needleMemory length.  */
    if (hayStackMemoryLength < needleMemoryLength)
    {
        return NULL;
    }

    endMemory = hayStackMemoryUChar + hayStackMemoryLength - needleMemoryLength;

    /* FAST-PATH: Agulha de tamanho 2 com janela deslizante mascarada */
    if (needleMemoryLength == 2)
    {
        needleMemoryWindow = ((uint32_t)CANON_ELEMENT(needleMemoryUChar[0]) << 16) | CANON_ELEMENT(needleMemoryUChar[1]);
        hayStackMemoryWindow = ((uint32_t)CANON_ELEMENT(hayStackMemoryUChar[0]) << 16) | CANON_ELEMENT(hayStackMemoryUChar[1]);

        for (hayStackMemoryUChar++; hayStackMemoryUChar <= endMemory && hayStackMemoryWindow != needleMemoryWindow;)
        {
            /* Take the next byte and apply the mask before the bit shift */
            hayStackMemoryWindow = (hayStackMemoryWindow << 16) | CANON_ELEMENT(*++hayStackMemoryUChar);
        }
        return RETURN_TYPE_VOID(hayStackMemoryWindow == needleMemoryWindow ? RETURN_TYPE_VOID(hayStackMemoryUChar - 1) : RETURN_TYPE_VOID(NULL));
    }

    /* Use Two-Way algorithm for very long needles (case-insensitive variant).  */
    if (__builtin_expect(needleMemoryLength > 256, 0))
    {
        /* Assume-se que two_way_long_needle herda as macros CMP_FUNC=Memicmp e CANON_ELEMENT definidas no topo */
        return RETURN_TYPE_VOID(two_way_long_needle(hayStackMemoryUChar, hayStackMemoryLength, needleMemoryUChar, needleMemoryLength));
    }

    topNeedleMemoryLength = needleMemoryLength - 1;
    offset = 0;

    /* Initialize bad character shift hash table with canonical elements.  */
    Setmem(shift, sizeof(shift), 0);

    for (indexShift = 1; indexShift < topNeedleMemoryLength; indexShift++)
    {
        shift[MEMIMEM_HASH2(needleMemoryUChar + indexShift)] = indexShift;
    }

    shiftHashPosition = topNeedleMemoryLength - shift[MEMIMEM_HASH2(needleMemoryUChar + topNeedleMemoryLength)];
    shift[MEMIMEM_HASH2(needleMemoryUChar + topNeedleMemoryLength)] = topNeedleMemoryLength;

    /* Loop principal da busca Horspool modificada */
    for (; hayStackMemoryUChar <= endMemory;)
    {
        /* Skip past character pairs not in the needleMemory.  */
        do
        {
            hayStackMemoryUChar += topNeedleMemoryLength;
            shiftHashSearch = shift[MEMIMEM_HASH2(hayStackMemoryUChar)];
        } while (hayStackMemoryUChar <= endMemory && shiftHashSearch == 0);

        /* If the match is not at the endMemory of the needleMemory, shift to the endMemory
           and continue until we match the last 2 characters.  */
        hayStackMemoryUChar -= shiftHashSearch;
        if (shiftHashSearch < topNeedleMemoryLength)
        {
            continue;
        }

        /* The last 2 characters match. If the needleMemory is long, check a
           fixed number of characters first to quickly filter out mismatches.  */
        /* Reuse the Memicmp written above to validate the block */
        if (topNeedleMemoryLength <= 15 || Memicmp(hayStackMemoryUChar + offset, needleMemoryUChar + offset, sizeof(long)) == 0)
        {
            if (Memicmp(hayStackMemoryUChar, needleMemoryUChar, topNeedleMemoryLength) == 0)
            {
                return RETURN_TYPE_VOID(hayStackMemoryUChar);
            }

            /* Adjust filter offset when it doesn't find the mismatch.  */
            offset = (offset >= sizeof(long) ? offset : topNeedleMemoryLength) - sizeof(long);
        }

        /* Skip based on matching the last 2 characters.  */
        hayStackMemoryUChar += shiftHashPosition;
    }

    return RETURN_TYPE_VOID(NULL);
}

__EXTERN_C_END

#undef MEMMEM_AVAILABLE
#undef CANON_ELEMENT
#undef CMP_FUNC
#undef MAX
