/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memicmp.h"

//--------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

Int8 Memicmp(const void* destMemory, const void* srcMemory, UInt32 lengthMemory)
{
    typedef uintptr_t word_t;
    const UChar* pDest;
    const UChar* pSrc;
    UInt32 wordSize;
    UInt32 wordMask;
    const word_t* wDest;
    const word_t* wSrc;
    UChar firstCharacter, secondCharacter;

    // Return early if lengths are zero or pointers point to the exact same memory address
    if (!lengthMemory || destMemory == srcMemory)
    {
        return 0;
    }

    pDest = (const UChar*)destMemory;
    pSrc = (const UChar*)srcMemory;
    wordSize = sizeof(word_t);
    wordMask = wordSize - 1;

    /*
     * PHASE 1: Align the first pointer (destMemory) to the CPU word boundary.
     * Evaluates byte-by-byte with case insensitivity until alignment is reached.
     */
    while (((uintptr_t)pDest & wordMask) != 0 && lengthMemory > 0)
    {
        firstCharacter = *pDest;
        secondCharacter = *pSrc;

        if (firstCharacter != secondCharacter)
        {
            // O(1) ASCII conversion: if 'A'-'Z', set the 5th bit (0x20) to make it lower case
            firstCharacter = (firstCharacter >= 'A' && firstCharacter <= 'Z') ? (firstCharacter | 0x20) : firstCharacter;
            secondCharacter = (secondCharacter >= 'A' && secondCharacter <= 'Z') ? (secondCharacter | 0x20) : secondCharacter;

            if (firstCharacter != secondCharacter)
            {
                return (firstCharacter < secondCharacter) ? -1 : 1;
            }
        }
        pDest++;
        pSrc++;
        lengthMemory--;
    }

    /*
     * PHASE 2: Advanced Block Processing (Fast-Path Exact Match)
     * If both memory regions are aligned, we can read full CPU registers.
     * We scan for EXACT matches to skip over identical data at maximum speed.
     */
    if (((uintptr_t)pSrc & wordMask) == 0)
    {
        wDest = (const word_t*)pDest;
        wSrc = (const word_t*)pSrc;

        while (lengthMemory >= wordSize)
        {
            if (*wDest != *wSrc)
            {
                // A difference was detected. It could be a completely different word, 
                // or just a difference in case (e.g., "TEXT" vs "text").
                // Break to Phase 3 to resolve the case-insensitivity byte-by-byte.
                break;
            }
            wDest++;
            wSrc++;
            lengthMemory -= wordSize;
        }

        // Re-synchronize byte pointers
        pDest = (const UChar*)wDest;
        pSrc = (const UChar*)wSrc;
    }

    /*
     * PHASE 3: Tail Cleanup and Case-Insensitive Resolver
     * Processes any remaining trailing bytes, OR processes the specific word
     * where Phase 2 detected a divergence.
     */
    while (lengthMemory > 0)
    {
        firstCharacter = *pDest;
        secondCharacter = *pSrc;

        if (firstCharacter != secondCharacter)
        {
            // Convert to lowercase using bitwise OR
            firstCharacter = (firstCharacter >= 'A' && firstCharacter <= 'Z') ? (firstCharacter | 0x20) : firstCharacter;
            secondCharacter = (secondCharacter >= 'A' && secondCharacter <= 'Z') ? (secondCharacter | 0x20) : secondCharacter;

            if (firstCharacter != secondCharacter)
            {
                return (firstCharacter < secondCharacter) ? -1 : 1;
            }
        }
        pDest++;
        pSrc++;
        lengthMemory--;
    }

    return 0; // Both memory blocks are entirely equal (case-insensitively)
}

__EXTERN_C_END
