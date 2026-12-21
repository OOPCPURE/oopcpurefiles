/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Setmem.h"

//--------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

void* Setmem(void* destMemory, UInt32 lengthMemory, UInt8 tokenValue)
{
    typedef uintptr_t word_t;
    UChar* destMemoryAlign;
    UInt32 wordSize;
    word_t repeated_token;

    // Return early if there is nothing to set or pointer is invalid
    if (!lengthMemory || !destMemory)
    {
        return RETURN_TYPE_VOID(destMemory);
    }

    destMemoryAlign = (UChar*)destMemory;
    wordSize = sizeof(word_t);

    /* Broadcast the byte across a word using shifts only (no multiply or
       divide). Portable and fast even on MCUs without a hardware multiplier
       -- the old tokenValue * (~0 / 255) needed a wide multiply. */
    repeated_token = (word_t)tokenValue;
    repeated_token |= repeated_token << 8;
    repeated_token |= repeated_token << 16;
#if UINTPTR_MAX > 0xFFFFFFFFu
    repeated_token |= repeated_token << 32;
#endif

#if RFC_UNALIGNED_OK
    /*
     * Unaligned-capable target (x86/x64, ARMv7-M+, ...): no byte head/tail
     * loops. Cover the head and tail with single (possibly unaligned) word
     * stores and fill the ALIGNED interior with aligned word stores, which the
     * compiler can widen (e.g. STRD). memset writes the same value everywhere,
     * so the head/tail/interior overlaps are harmless.
     */
    if (lengthMemory >= wordSize * 2)
    {
        UChar*  dend = destMemoryAlign + lengthMemory;
        word_t* w    = (word_t*)(((uintptr_t)destMemoryAlign + wordSize) & ~(uintptr_t)(wordSize - 1));
        word_t* wend = (word_t*)((uintptr_t)dend & ~(uintptr_t)(wordSize - 1));

        RFC_USTORE(destMemoryAlign, repeated_token);   /* head (may be unaligned) */
        while ((UInt32)(wend - w) >= 4)                /* aligned interior, unrolled x4 */
        {
            w[0] = repeated_token;                     /* -> STRD; explicit unroll keeps */
            w[1] = repeated_token;                     /*    the compiler from folding    */
            w[2] = repeated_token;                     /*    this into a memset() call.   */
            w[3] = repeated_token;
            w += 4;
        }
        while (w < wend)
        {
            *w++ = repeated_token;
        }
        RFC_USTORE(dend - wordSize, repeated_token);   /* tail (may be unaligned) */
    }
    else if (lengthMemory >= wordSize)
    {
        /* [wordSize, 2*wordSize): two overlapping word stores cover everything. */
        RFC_USTORE(destMemoryAlign, repeated_token);
        RFC_USTORE(destMemoryAlign + lengthMemory - wordSize, repeated_token);
    }
    else
    {
        while (lengthMemory--)
        {
            *destMemoryAlign++ = (UChar)tokenValue;
        }
    }
#else
    {
        /* Strict-alignment target (e.g. Cortex-M0): align, then word-fill, then
           byte tail. */
        UInt32 wordMask = wordSize - 1;
        UInt32 alignmentOffset;
        word_t* destWord;

        /* PHASE 1: byte-fill up to word alignment. */
        if ((uintptr_t)destMemoryAlign & wordMask)
        {
            alignmentOffset = wordSize - (UInt32)((uintptr_t)destMemoryAlign & wordMask);
            if (alignmentOffset > lengthMemory)
            {
                alignmentOffset = lengthMemory;
            }
            lengthMemory -= alignmentOffset;
            while (alignmentOffset--)
            {
                *destMemoryAlign++ = (UChar)tokenValue;
            }
        }

        /* PHASE 2: word blocks, unrolled x4. */
        if (lengthMemory >= wordSize)
        {
            destWord = (word_t*)destMemoryAlign;
            while (lengthMemory >= (wordSize * 4))
            {
                destWord[0] = repeated_token;
                destWord[1] = repeated_token;
                destWord[2] = repeated_token;
                destWord[3] = repeated_token;
                destWord += 4;
                lengthMemory -= (wordSize * 4);
            }
            while (lengthMemory >= wordSize)
            {
                *destWord++ = repeated_token;
                lengthMemory -= wordSize;
            }
            destMemoryAlign = (UChar*)destWord;
        }

        /* PHASE 3: trailing bytes. */
        while (lengthMemory--)
        {
            *destMemoryAlign++ = (UChar)tokenValue;
        }
    }
#endif

    return RETURN_TYPE_VOID(destMemory); // Standard POSIX behavior: return original pointer
}

__EXTERN_C_END


