/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memcpy.h"
#include "Memchr.h"
#include "Strlen.h"
#include "Strcat_s.h"

//------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

__errno_t Strcat_s(char * destMemory, UInt32 destMemoryLengthMax, char * srcMemory)
{
    UInt32 destMemoryLength = 0;
    char* destEnd;
    char* srcEnd;
    UInt32 srcLength;

    if ( !destMemory || !destMemoryLengthMax || CHECK_RSIZE(destMemoryLengthMax) || !srcMemory )
    {
        return(-1);
    }
    destMemoryLength = Strlen(destMemory);
    if (destMemoryLength >= destMemoryLengthMax)
    {
        return(-1);
    }

    /* Empty source: nothing to append; the destination is already valid. */
    if (!*srcMemory)
    {
        return(0);
    }

    /* PHASE 1: Ultra-fast location of the destination string's end. */
    destEnd = destMemory + destMemoryLength;

    /* PHASE 2: Determination of the exact size of the source string. */
    if ( (srcEnd = (char*)Memchr(srcMemory, '\0', SIZE_MAX )) != NULL )
    {
    /* Calculate the total size + 1 byte to include the terminating '\0' */
        srcLength = (UInt32)(srcEnd - srcMemory) + 1;

        /* Bounds check: the concatenated result (current length + appended
           bytes including the terminating '\0') must fit in the buffer.
           Without this the "_s" variant would overflow destMemory. */
        if ( destMemoryLength + srcLength > destMemoryLengthMax )
        {
            return(-1);
        }
        Memcpy(destEnd, srcMemory, srcLength);
        return(0);
    }
    return(-1);
}

__EXTERN_C_END
