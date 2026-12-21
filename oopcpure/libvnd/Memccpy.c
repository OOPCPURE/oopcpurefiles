/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memccpy.h"

//-----------------------------------------------------------------------------------
__EXTERN_C

void* Memccpy(void* destMemory, void* srcMemory, UInt8 endToken, UInt32 lengthMemory)
{
    typedef uintptr_t word_t;
    UChar* destMemoryAlign;
    UChar* srcMemoryAlign;
    UInt32 wordSize;
    UInt32 wordMask;
    UInt32 alignmentOffset;
    word_t* destWord;
    word_t* srcWord;
    word_t lomagic, himagic, repeated_c, wordValue, xorValue;

    // Return early if there is nothing to evaluate
    if (!lengthMemory || !destMemory || !srcMemory)
    {
        return RETURN_TYPE_VOID(NULL);
    }

    // Unlike memcpy, we cannot simply return if (destMemory == srcMemory) 
    // because memccpy must still locate the endToken and return the pointer 
    // after it. Allowing it to fall through handles this correctly.

    destMemoryAlign = (UChar*)destMemory;
    srcMemoryAlign = (UChar*)srcMemory;

    // Define the native CPU word size
    wordSize = sizeof(word_t);
    wordMask = wordSize - 1;

    /*
     * PHASE 1: Align the destination pointer to the CPU word boundary.
     * We copy byte-by-byte, checking for the endToken on every transfer.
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
            *destMemoryAlign = *srcMemoryAlign;
            if (*destMemoryAlign == endToken)
            {
                return RETURN_TYPE_VOID(destMemoryAlign + 1);
            }
            destMemoryAlign++;
            srcMemoryAlign++;
        }
    }

    /*
     * PHASE 2: Advanced Block Copying with Bitwise Token Detection
     * If source and destination share alignment, we process full CPU registers.
     * We simultaneously copy data and check for the token using Mycroft's trick.
     */
    if (((uintptr_t)srcMemoryAlign & wordMask) == 0 && lengthMemory >= wordSize)
    {
        destWord = (word_t*)destMemoryAlign;
        srcWord = (word_t*)srcMemoryAlign;

        // Generate magic constants for the bitwise check
        lomagic = (word_t)(~(word_t)0) / 255;
        himagic = lomagic * 128;
        repeated_c = endToken * lomagic;

        // Unroll the loop to process blocks of 4 words per iteration 
        while (lengthMemory >= (wordSize * 4))
        {
            // Word 0
            wordValue = srcWord[0];
            xorValue = wordValue ^ repeated_c;
            if ((xorValue - lomagic) & ~xorValue & himagic)
            {
                break;
            }
            destWord[0] = wordValue;

            // Word 1
            wordValue = srcWord[1];
            xorValue = wordValue ^ repeated_c;
            if ((xorValue - lomagic) & ~xorValue & himagic) 
            { 
                destWord += 1; 
                srcWord += 1; 
                lengthMemory -= wordSize; 
                break; 
            }
            destWord[1] = wordValue;

            // Word 2
            wordValue = srcWord[2];
            xorValue = wordValue ^ repeated_c;
            
            if ((xorValue - lomagic) & ~xorValue & himagic) 
            { 
                destWord += 2; 
                srcWord += 2; 
                lengthMemory -= (wordSize * 2); 
                break; 
            }
            destWord[2] = wordValue;

            // Word 3
            wordValue = srcWord[3];
            xorValue = wordValue ^ repeated_c;
            if ((xorValue - lomagic) & ~xorValue & himagic) 
            { 
                destWord += 3; 
                srcWord += 3; 
                lengthMemory -= (wordSize * 3); 
                break; 
            }
            destWord[3] = wordValue;

            destWord += 4;
            srcWord += 4;
            lengthMemory -= (wordSize * 4);
        }

        // Process remaining single words (if we broke out or have < 4 words left)
        while (lengthMemory >= wordSize)
        {
            wordValue = *srcWord;
            xorValue = wordValue ^ repeated_c;

            if ((xorValue - lomagic) & ~xorValue & himagic)
            {
                break; // Token detected in this word! Let Phase 3 handle the exact byte.
            }

            *destWord++ = wordValue;
            srcWord++;
            lengthMemory -= wordSize;
        }

        // Re-synchronize byte pointers
        destMemoryAlign = (UChar*)destWord;
        srcMemoryAlign = (UChar*)srcWord;
    }

    /*
     * PHASE 3: Tail Cleanup / Exact Match Resolver
     * If Phase 2 was interrupted by a token detection, this loop processes
     * the interrupted word byte-by-byte to stop exactly at the endToken.
     * Otherwise, it just cleans up trailing unaligned bytes.
     */
    while (lengthMemory--)
    {
        *destMemoryAlign = *srcMemoryAlign;
        if (*destMemoryAlign == endToken)
        {
            return RETURN_TYPE_VOID(destMemoryAlign + 1); // Returns pointer to byte after the token
        }
        destMemoryAlign++;
        srcMemoryAlign++;
    }

    return RETURN_TYPE_VOID(NULL); // Token not found within lengthMemory
}

__EXTERN_C_END
