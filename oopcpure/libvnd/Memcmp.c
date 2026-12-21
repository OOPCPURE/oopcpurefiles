/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memcmp.h"

//-----------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

Int32 Memcmp(void *destMemory, void *srcMemory, UInt32 lengthMemory)
{
    UChar *dstMemoryUInt8 = __PUChar(destMemory);
    UChar *srcMemoryUInt8 = __PUChar(srcMemory);

    /* Fast path: both pointers word-aligned -> compare TWO words per step.
       Loading each pair into locals before the compare lets the compiler emit
       LDRD (one instruction per two words) on ARM; the `||` short-circuit would
       otherwise make the second load conditional and block the pairing. Valid
       on every target (aligned access, incl. strict-align M0). A mismatching
       pair drops to the byte loop below, which finds the exact differing byte
       and returns the correctly-signed result (endianness-independent). */
    if ((((uintptr_t)dstMemoryUInt8 | (uintptr_t)srcMemoryUInt8) & 3u) == 0u)
    {
        /* Both >= 4-byte aligned: compare in 8-byte chunks. Reading each chunk
           as a 4-byte-aligned 64-bit value makes the compiler emit LDRD on ARM
           (one instruction per two words); width-independent (8 bytes/step). A
           mismatching chunk drops to the byte loop below, which locates the
           exact differing byte and returns the correctly-signed result
           (endianness-independent). */
        while (lengthMemory >= 8u)
        {
            if (RFC_LOAD64A4(dstMemoryUInt8) != RFC_LOAD64A4(srcMemoryUInt8))
            {
                break;
            }
            dstMemoryUInt8 += 8;
            srcMemoryUInt8 += 8;
            lengthMemory   -= 8u;
        }
    }
#if RFC_UNALIGNED_OK
    else
    {
        /* At least one pointer unaligned (target allows unaligned loads):
           word compare via unaligned single-word loads (LDR, not LDRD). */
        const UInt32 wordSizeU = (UInt32)sizeof(uintptr_t);
        while (lengthMemory >= wordSizeU)
        {
            if (RFC_ULOAD(dstMemoryUInt8) != RFC_ULOAD(srcMemoryUInt8))
            {
                break;
            }
            dstMemoryUInt8 += wordSizeU;
            srcMemoryUInt8 += wordSizeU;
            lengthMemory   -= wordSizeU;
        }
    }
#endif

    while (lengthMemory--)
    {
        if (*dstMemoryUInt8 != *srcMemoryUInt8)
        {
            /* Widen to Int32 before subtracting: the difference of two
               unsigned bytes spans -255..255 and does not fit in Int8. */
            return ((Int32)*dstMemoryUInt8 - (Int32)*srcMemoryUInt8);
        }
        dstMemoryUInt8++;
        srcMemoryUInt8++;
    }

    return(0);
}

__EXTERN_C_END
