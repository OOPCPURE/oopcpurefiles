/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memcpy.h"
#include "Setmem.h"
#include "Setmem_s.h"

//----------------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

void* Setmem_s(void* destMemory, UInt32 lengthMemory, void* tokenValue, UInt16 tokenValueLength)
{
    typedef uintptr_t word_t;
    UChar* destMemoryAlign = (UChar*)destMemory;
    UChar* token = (UChar*)tokenValue;
    UInt32 wordSize = sizeof(word_t);
    UInt32 wordMask = wordSize - 1;
    UInt16 tokenIndex = 0;
    UInt32 alignmentOffset;

    // Return early if there are invalid parameters or nothing to set
    if (!lengthMemory || !destMemory || !tokenValue || !tokenValueLength)
    {
        return RETURN_TYPE_VOID(destMemory);
    }

    // Fast path for 1-byte token: delegates to the previously optimized Setmem
    if (tokenValueLength == 1)
    {
        return RETURN_TYPE_VOID(Setmem(destMemory, lengthMemory, token[0]));
    }

    /*
     * PHASE 1: Align the destination pointer to the CPU word boundary.
     * Progresses byte-by-byte while tracking tokenIndex, satisfying the
     * requirement to perfectly sync the initialization value upon alignment.
     */
    if ((uintptr_t)destMemoryAlign & wordMask)
    {
        alignmentOffset = wordSize - ((uintptr_t)destMemoryAlign & wordMask);
        if (alignmentOffset > lengthMemory)
        {
            alignmentOffset = lengthMemory;
        }

        lengthMemory -= alignmentOffset;
        while (alignmentOffset--)
        {
            *destMemoryAlign++ = token[tokenIndex++];
            if (tokenIndex >= tokenValueLength) tokenIndex = 0;
        }
    }

    /*
     * PHASE 2: Advanced Pattern Block Copying
     */
    if (lengthMemory > 0)
    {
        // Sub-case 2A: The token divides perfectly into the CPU word.
        if (wordSize % tokenValueLength == 0)
        {
            word_t patternWord = 0;
            UChar* patternBytes = (UChar*)&patternWord;
            UInt16 tempIndex = tokenIndex;

            // Synthesize the CPU word starting exactly from the shifted offset
            for (UInt32 indexPattern = 0; indexPattern < wordSize; indexPattern++)
            {
                patternBytes[indexPattern] = token[tempIndex++];
                if (tempIndex >= tokenValueLength)
                {
                    tempIndex = 0;
                }
            }

            word_t* destWord = (word_t*)destMemoryAlign;

            // Blast data through registers (Unrolled Loop)
            while (lengthMemory >= (wordSize * 4))
            {
                destWord[0] = patternWord;
                destWord[1] = patternWord;
                destWord[2] = patternWord;
                destWord[3] = patternWord;
                destWord += 4;
                lengthMemory -= (wordSize * 4);
            }

            while (lengthMemory >= wordSize)
            {
                *destWord++ = patternWord;
                lengthMemory -= wordSize;
            }

            destMemoryAlign = (UChar*)destWord;

            // Advance tokenIndex based on remaining length (tail prediction)
            // For perfectly divisible words, the core tokenIndex logic is maintained inherently.
        }else
        {
            // Sub-case 2B: Arbitrary token sizes (Exponential Block Doubling).
            // Calculate how many bytes we need to write to guarantee we have 
            // at least one full continuous token cycle stored in destMemory.
            UInt32 totalWritten = (UInt32)(destMemoryAlign - (UChar*)destMemory);
            UInt32 syncRemainder = totalWritten % tokenValueLength;

            UInt32 initialSyncSize = (totalWritten == 0) ? tokenValueLength : (tokenValueLength - syncRemainder);
            if (initialSyncSize == tokenValueLength && totalWritten > 0)
            {
                initialSyncSize = 0; // The pattern is already perfectly synced
            }

            if (lengthMemory > initialSyncSize)
            {
                // Write the seed bytes to complete the sync block
                lengthMemory -= initialSyncSize;
                while (initialSyncSize--)
                {
                    *destMemoryAlign++ = token[tokenIndex++];
                    if (tokenIndex >= tokenValueLength) tokenIndex = 0;
                }

                // The valid block size is now guaranteed to be a multiple of tokenValueLength.
                // We use Memcpy to copy the established pattern from the beginning of destMemory
                // over the remainder of the buffer, doubling the size exponentially.
                UInt32 blockSize = (UInt32)(destMemoryAlign - (UChar*)destMemory);

                while ( lengthMemory >= blockSize )
                {
                    Memcpy(destMemoryAlign, destMemory, blockSize);
                    destMemoryAlign += blockSize;
                    lengthMemory -= blockSize;
                    blockSize *= 2; // Exponential speedup
                }

                // Copy any remaining block section (partial tail handled perfectly here)
                if (lengthMemory > 0)
                {
                    Memcpy(destMemoryAlign, destMemory, lengthMemory);
                    destMemoryAlign += lengthMemory;
                    lengthMemory = 0; // Zeroed out to skip Phase 3
                }
            }
        }
    }

    /*
     * PHASE 3: Tail Cleanup
     * Fills the trailing bytes if we processed sub-case 2A, or if lengthMemory
     * was smaller than the required seed in sub-case 2B. Will safely leave a
     * partial token string correctly.
     */
    while (lengthMemory--)
    {
        *destMemoryAlign++ = token[tokenIndex++];
        if (tokenIndex >= tokenValueLength)
        {
            tokenIndex = 0;
        }
    }

    return RETURN_TYPE_VOID(destMemory);
}

__EXTERN_C_END
