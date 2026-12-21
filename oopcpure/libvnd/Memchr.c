/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memchr.h"

//---------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

void *Memchr( void *srcMemory, UInt8 character, UInt32 lengthMemory) 
{
    typedef uintptr_t word_t;
    UChar *srcMemoryAlign;
    UChar target;
    UInt32 wordSize;
    UInt32 wordMask;
    const word_t *srcWord;
    word_t lomagic, himagic, repeated_c, wordValue;

    if (!lengthMemory || !srcMemory) 
    {
        return RETURN_TYPE_VOID(NULL);
    }

    srcMemoryAlign = (UChar *)srcMemory;
    target = (UChar)character;
    wordSize = sizeof(word_t);
    wordMask = wordSize - 1;

    /*
     * PHASE 1: Align the source pointer to the CPU word boundary.
     * Evaluates byte-by-byte until the pointer is fully aligned.
     */
    while (((uintptr_t)srcMemoryAlign & wordMask) != 0) 
    {
        if (*srcMemoryAlign == target) 
        {
            return RETURN_TYPE_VOID(srcMemoryAlign);
        }
        srcMemoryAlign++;
        lengthMemory--;
        
        if (lengthMemory == 0) 
        {
            return RETURN_TYPE_VOID(NULL);
        }
    }

    /*
     * PHASE 2: Advanced Block Processing (Word Chunks + Zero Byte Detection)
     * Reads full CPU words. We replicate the target byte across the word 
     * and XOR it. If the target was present, the XOR produces a 0x00 byte. 
     */
    if (lengthMemory >= wordSize) 
    {
        srcWord = (const word_t *)srcMemoryAlign;
        
        // Generate magic constants dynamically based on CPU word size.
        // Division by 255 (0xFF) on UINTPTR_MAX fills the word with 0x01.
        lomagic = (word_t)(~(word_t)0) / 255;  // Results in 0x01010101...
        himagic = lomagic * 128;               // Results in 0x80808080...
        repeated_c = target * lomagic;         // Replicates the target byte (e.g. 0xABABABAB...)

        // Unroll the loop for blocks of 4 words per iteration
        while (lengthMemory >= (wordSize * 4)) 
        {
            wordValue = srcWord[0] ^ repeated_c;
            if ((wordValue - lomagic) & ~wordValue & himagic) 
            {
                break;
            }
            
            wordValue = srcWord[1] ^ repeated_c;
            if ((wordValue - lomagic) & ~wordValue & himagic) 
            { 
                srcWord += 1; 
                lengthMemory -= wordSize; 
                break; 
            }
            
            wordValue = srcWord[2] ^ repeated_c;
            if ((wordValue - lomagic) & ~wordValue & himagic) 
            { 
                srcWord += 2; 
                lengthMemory -= (wordSize * 2); 
                break; 
            }
            
            wordValue = srcWord[3] ^ repeated_c;
            if ((wordValue - lomagic) & ~wordValue & himagic) 
            { 
                srcWord += 3; 
                lengthMemory -= (wordSize * 3); 
                break; 
            }

            srcWord += 4;
            lengthMemory -= (wordSize * 4);
        }

        // Process remaining full single words if we broke out of the unrolled loop
        // or if we have less than 4 words remaining.
        while (lengthMemory >= wordSize) 
        {
            wordValue = *srcWord ^ repeated_c;
            
            // The bitwise magic checks if ANY byte in 'wordValue' is zero.
            if ((wordValue - lomagic) & ~wordValue & himagic) 
            {
                break; // Target found in this word! Hand over to Phase 3.
            }
            srcWord++;
            lengthMemory -= wordSize;
        }

        // Re-synchronize byte pointers
        srcMemoryAlign = __PUChar(srcWord);
    }

    /*
     * PHASE 3: Tail Cleanup (and Exact Match Finder)
     * If Phase 2 found a match, this loop will quickly locate the exact byte.
     * Otherwise, it checks the final remaining unaligned bytes.
     */
    while (lengthMemory--) 
    {
        if (*srcMemoryAlign == target) 
        {
            return RETURN_TYPE_VOID(srcMemoryAlign);
        }
        srcMemoryAlign++;
    }

    return RETURN_TYPE_VOID(NULL);
}

__EXTERN_C_END

