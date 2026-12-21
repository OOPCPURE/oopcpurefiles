/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memmem.h"
#include "Memchr.h"
#include "Memcmp.h"
#include "Setmem.h"

/* Use the project's own comparator for the Two-Way (>256) path instead of the
   libc memcmp that strtwoway.h defaults to -- keeps the module libc-free.
   CANON_ELEMENT is left as the identity default (memmem is case-sensitive). */
#define CMP_FUNC(p1, p2, l) Memcmp((p1), (p2), (UInt32)(l))
#include "strtwoway.h"

/* Fast memmem algorithm with guaranteed linear-time performance.
   Small needles up to size 2 use a dedicated linear search.  Longer needles
   up to size 256 use a novel modified Horspool algorithm.  It hashes pairs
   of characters to quickly skip past mismatches.  The main search loop only
   exits if the last 2 characters match, avoiding unnecessary calls to memcmp
   and allowing for a larger skip if there is no match.  A self-adapting
   filtering check is used to quickly detect mismatches in long needles.
   By limiting the needleMemory length to 256, the shift table can be reduced to 8
   bits per entry, lowering preprocessing overhead and minimizing cache effects.
   The limit also implies worst-case performance is linear.
   Needles larger than 256 characters use the linear-time Two-Way algorithm.  */
   
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

void * Memmem( void *hayStackMemory, UInt32 hayStackMemoryLength, void *needleMemory, UInt32 needleMemoryLength )
{
    UChar *hayStackMemoryUChar = hayStackMemory;
    UChar *needleMemoryUChar = needleMemory;
    UChar *endMemory;
    UInt32 needleMemoryWindow, hayStackMemoryWindow;
    UInt8  shift[MEM_SHIFT_LENGTH];
    UInt32  shiftHashSearch, shiftHashPosition;
    UInt32  topNeedleMemoryLength;
    UInt32  offset;
    UInt32  indexShift;
    
    if ( needleMemoryLength == 0 )
    {
        return RETURN_TYPE_VOID(hayStackMemoryUChar);
    }
    if ( needleMemoryLength == 1 )
    {
        return RETURN_TYPE_VOID(Memchr(hayStackMemoryUChar, needleMemoryUChar[0], hayStackMemoryLength));
    }

    /* Ensure hayStackMemory length is >= needleMemory length.  */
    if (hayStackMemoryLength < needleMemoryLength)
    {
        return NULL;
    }

    endMemory = hayStackMemoryUChar + hayStackMemoryLength - needleMemoryLength;

    if (needleMemoryLength == 2) 
    {
        needleMemoryWindow = ((uint32_t)needleMemoryUChar[0] << 16) | needleMemoryUChar[1];
        hayStackMemoryWindow = ((uint32_t)hayStackMemoryUChar[0] << 16) | hayStackMemoryUChar[1];
                 
        for (hayStackMemoryUChar++; hayStackMemoryUChar <= endMemory && hayStackMemoryWindow != needleMemoryWindow;)
        {
            hayStackMemoryWindow = hayStackMemoryWindow << 16 | *++hayStackMemoryUChar;
        }
        return RETURN_TYPE_VOID(hayStackMemoryWindow == needleMemoryWindow ? RETURN_TYPE_VOID(hayStackMemoryUChar - 1) : RETURN_TYPE_VOID(NULL));
    }

    /* Use Two-Way algorithm for very long needles.  */
    if (__builtin_expect(needleMemoryLength > 256, 0))
    {
        return RETURN_TYPE_VOID(two_way_long_needle(hayStackMemoryUChar, hayStackMemoryLength, needleMemoryUChar, needleMemoryLength));
    }

    topNeedleMemoryLength = needleMemoryLength - 1;
    offset = 0;

    /* Initialize bad character shift hash table.  */
    Setmem(shift, sizeof(shift), 0);
    for (indexShift = 1; indexShift < topNeedleMemoryLength; indexShift++)
    {
        shift[MEMMEM_HASH2(needleMemoryUChar + indexShift)] = indexShift;
    }
    shiftHashPosition = topNeedleMemoryLength - shift[MEMMEM_HASH2(needleMemoryUChar + topNeedleMemoryLength)];
    shift[MEMMEM_HASH2(needleMemoryUChar + topNeedleMemoryLength)] = topNeedleMemoryLength;

    for (; hayStackMemoryUChar <= endMemory;) 
    {
        /* Skip past character pairs not in the needleMemory.  */
        do 
        {
            hayStackMemoryUChar += topNeedleMemoryLength;
            shiftHashSearch = shift[MEMMEM_HASH2(hayStackMemoryUChar)];
        } while (hayStackMemoryUChar <= endMemory && shiftHashSearch == 0);

        /* If the match is not at the endMemory of the needleMemory, shift to the endMemory
           and continue until we match the last 2 characters.  */
        hayStackMemoryUChar -= shiftHashSearch;
        if (shiftHashSearch < topNeedleMemoryLength)
        {
            continue;
        }

        /* The last 2 characters match.  If the needleMemory is long, check a
           fixed number of characters first to quickly filter out mismatches.  */
        if (topNeedleMemoryLength <= 15 || Memcmp(hayStackMemoryUChar + offset, needleMemoryUChar + offset, sizeof(long)) == 0) 
        {
            if (Memcmp(hayStackMemoryUChar, needleMemoryUChar, topNeedleMemoryLength) == 0)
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

