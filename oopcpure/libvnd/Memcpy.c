/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memcpy.h"

//---------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

static void *MemcpyStartFinish(void * destMemory, void * srcMemory, UInt32 lengthMemory) 
{
    typedef uintptr_t word_t;
    UChar *destMemoryAlign;
    UChar *srcMemoryAlign;
    UInt32 wordSize;
    UInt32 wordMask;
    UInt32 alignmentOffset;
    word_t *destWord;
    word_t *srcWord;
        
    // Return early if there is nothing to copy or pointers match
    if (destMemory == srcMemory || !lengthMemory) 
    {
        return RETURN_TYPE_VOID(destMemory);
    }

    // Set pointers to the end of the buffers for backward traversal
    destMemoryAlign = __PUChar(destMemory) + lengthMemory;
    srcMemoryAlign  = __PUChar(srcMemory) + lengthMemory;

    // Define the native CPU word size
    wordSize = sizeof(word_t);
    wordMask = wordSize - 1;

    /*
     * PHASE 1: Align the destination pointer to the CPU word boundary.
     * Moving backwards, the number of bytes we need to copy to reach an 
     * aligned address (...00) is exactly the remainder of the address.
     */
    alignmentOffset = (uintptr_t)destMemoryAlign & wordMask;

    if (alignmentOffset > 0) 
    {
        if (alignmentOffset > lengthMemory) 
        {
            alignmentOffset = lengthMemory;
        }
        
        lengthMemory -= alignmentOffset;
        while (alignmentOffset--) 
        {
            // Pre-decrement pointers to copy backwards
            *(--destMemoryAlign) = *(--srcMemoryAlign);
        }
    }

    /*
     * PHASE 2: Advanced Block Copying (Word Chunks + Loop Unrolling)
     * Moving backwards. If source and destination share alignment, 
     * we utilize CPU registers to move full words.
     */
    if (((uintptr_t)srcMemoryAlign & wordMask) == 0) 
    {
        destWord = (word_t *)destMemoryAlign;
        srcWord = (word_t *)srcMemoryAlign;

        // Unroll the loop to process blocks of 4 words per iteration.
        // We step back 4 words at a time, then copy them.
        while (lengthMemory >= (wordSize * 4)) 
        {
            destWord -= 4;
            srcWord -= 4;
            
            // Copying downwards maintains backward integrity and avoids 
            // internal block overlapping issues.
            destWord[3] = srcWord[3];
            destWord[2] = srcWord[2];
            destWord[1] = srcWord[1];
            destWord[0] = srcWord[0];
            
            lengthMemory -= (wordSize * 4);
        }

        // Process remaining full single words
        while (lengthMemory >= wordSize) 
        {
            *(--destWord) = *(--srcWord);
            lengthMemory -= wordSize;
        }

        // Re-synchronize byte pointers
        destMemoryAlign = (UChar *)destWord;
        srcMemoryAlign = (UChar *)srcWord;
    }

    /*
     * PHASE 3: Tail Cleanup
     * Copy any remaining leading bytes (the "start" of the original buffer).
     */
    while (lengthMemory--) 
    {
        *(--destMemoryAlign) = *(--srcMemoryAlign);
    }

    return RETURN_TYPE_VOID(destMemory);
}

/*
 * Aligned, non-overlapping bulk word copy. The `restrict` qualifiers let the
 * compiler assume no aliasing and batch the transfers into LDM/STM (or
 * LDRD/STRD) on ARM. Call ONLY when the regions do not overlap and both
 * pointers are word-aligned.
 */
static void MemcpyWordsRestrict(uintptr_t * RFC_RESTRICT destWords,
                                const uintptr_t * RFC_RESTRICT srcWords,
                                UInt32 wordCount)
{
    while (wordCount >= 8)
    {
        destWords[0] = srcWords[0];
        destWords[1] = srcWords[1];
        destWords[2] = srcWords[2];
        destWords[3] = srcWords[3];
        destWords[4] = srcWords[4];
        destWords[5] = srcWords[5];
        destWords[6] = srcWords[6];
        destWords[7] = srcWords[7];
        destWords += 8;
        srcWords  += 8;
        wordCount -= 8;
    }
    while (wordCount--)
    {
        *destWords++ = *srcWords++;
    }
}

//--------------------------------------------------------------------
void *Memcpy(void * destMemory, void * srcMemory, UInt32 lengthMemory)
{
    typedef uintptr_t word_t;
    UChar *destMemoryAlign  ;
    UChar *srcMemoryAlign   ;
    UInt32 wordSize         ;
    UInt32 wordMask         ;
    UInt32 alignmentOffset  ;
    word_t *destWord        ;
    word_t *srcWord         ;
        
    // Return early if there is nothing to copy or pointers match
    if (destMemory == srcMemory || !lengthMemory ) 
    {
        return RETURN_TYPE_VOID(destMemory);
    }
    
    /*
     * Overlap handling (memmove-safe): a forward copy corrupts data only when
     * the destination starts inside the source range, i.e. src < dest < src+len.
     * In that case copy backward via MemcpyStartFinish. Any other layout
     * (dest <= src, or no overlap) is safe forward. NB: compare as uintptr_t --
     * casting a pointer through UInt32 truncates the address on 64-bit targets.
     */
    if ( (uintptr_t)destMemory > (uintptr_t)srcMemory &&
         (uintptr_t)destMemory < (uintptr_t)srcMemory + lengthMemory )
    {
        return RETURN_TYPE_VOID(MemcpyStartFinish(destMemory, srcMemory, lengthMemory) );
    }

    /* Overlap-free? Then the aligned bulk path may assert `restrict` and let the
       compiler batch transfers into LDM/STM. Computed on the ORIGINAL operands
       (before Phase 1 advances the pointers / shrinks lengthMemory). */
    const int noOverlap = ((uintptr_t)srcMemory  >= (uintptr_t)destMemory + lengthMemory) ||
                          ((uintptr_t)destMemory >= (uintptr_t)srcMemory  + lengthMemory);

    destMemoryAlign = __PUChar(destMemory);
    srcMemoryAlign  = __PUChar(srcMemory);

    // Define the native CPU word size (2 bytes on 16-bit, 4 bytes on 32-bit, 8 bytes on 64-bit)
    wordSize = sizeof(word_t);
    wordMask = wordSize - 1;

    /*
     * PHASE 1: Align the destination pointer to the CPU word boundary.
     * Unaligned memory access can severely degrade performance on some CPUs 
     * or cause hardware faults on strict architectures.
     */
    if ((uintptr_t)destMemoryAlign & wordMask) 
    {
        // Calculate bytes needed to reach alignment
        alignmentOffset = wordSize - ((uintptr_t)destMemoryAlign & wordMask);
        if (alignmentOffset > lengthMemory) 
        {
            alignmentOffset = lengthMemory;
        }
        
        lengthMemory -= alignmentOffset;
        while (alignmentOffset--) 
        {
            *destMemoryAlign++ = *srcMemoryAlign++;
        }
    }

    /*
     * PHASE 2: Advanced Block Copying (Word Chunks + Loop Unrolling)
     * If the source and destination are aligned relative to each other,
     * we can blast data through using full CPU register sizes.
     */
    if (((uintptr_t)srcMemoryAlign & wordMask) == 0)
    {
        /* Both pointers word-aligned (dest via Phase 1). */
        destWord = (word_t *)destMemoryAlign;
        srcWord  = (word_t *)srcMemoryAlign;

        if (noOverlap)
        {
            /* No aliasing -> restrict helper; compiler batches into LDM/STM. */
            UInt32 wordCount = lengthMemory / wordSize;
            MemcpyWordsRestrict(destWord, srcWord, wordCount);
            destWord     += wordCount;
            srcWord      += wordCount;
            lengthMemory -= wordCount * wordSize;
        }
        else
        {
            /* Overlapping forward copy (dest < src): cannot assert restrict.
               Forward word copy is still safe because dest < src. */
            while (lengthMemory >= (wordSize * 4))
            {
                destWord[0] = srcWord[0];
                destWord[1] = srcWord[1];
                destWord[2] = srcWord[2];
                destWord[3] = srcWord[3];
                destWord += 4;
                srcWord  += 4;
                lengthMemory -= (wordSize * 4);
            }
            while (lengthMemory >= wordSize)
            {
                *destWord++ = *srcWord++;
                lengthMemory -= wordSize;
            }
        }
        destMemoryAlign = __PUChar(destWord);
        srcMemoryAlign  = __PUChar(srcWord);
    }
#if RFC_UNALIGNED_OK
    else
    {
        /* dest word-aligned, src unaligned: word copy via unaligned src loads
           (LDR handles unaligned on this target; LDRD/LDM cannot). */
        destWord = (word_t *)destMemoryAlign;
        srcWord  = (word_t *)srcMemoryAlign;   /* read only via RFC_ULOAD */
        while (lengthMemory >= (wordSize * 4))
        {
            destWord[0] = RFC_ULOAD(srcWord);
            destWord[1] = RFC_ULOAD(srcWord + 1);
            destWord[2] = RFC_ULOAD(srcWord + 2);
            destWord[3] = RFC_ULOAD(srcWord + 3);
            destWord += 4;
            srcWord  += 4;
            lengthMemory -= (wordSize * 4);
        }
        while (lengthMemory >= wordSize)
        {
            *destWord++ = RFC_ULOAD(srcWord);
            srcWord++;
            lengthMemory -= wordSize;
        }
        destMemoryAlign = __PUChar(destWord);
        srcMemoryAlign  = __PUChar(srcWord);
    }
#endif

    /*
     * PHASE 3: Tail Cleanup
     * Copy any remaining trailing bytes (0 to wordSize - 1).
     */
    while (lengthMemory--) 
    {
        *destMemoryAlign++ = *srcMemoryAlign++;
    }

    return(destMemory);
}

__EXTERN_C_END
