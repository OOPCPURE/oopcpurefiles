/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memchr.h"
#include "Memcpy.h"
#include "Strcat.h"

//-----------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

char* Strcat(char* destMemory, char* srcMemory)
{
    char* destEnd;
    char* srcEnd;
    UInt32 srcLength;

    /* FAST-PATH: Return immediately if the source is null or empty */
    if (!srcMemory || !destMemory || !*srcMemory )
    {
        return destMemory;
    }

    /* PHASE 1: Ultra-fast location of the destination string's end. */
    if ( (destEnd = (char*)Memchr(destMemory, '\0', SIZE_MAX)) != NULL )
    {
    /* PHASE 2: Determination of the exact size of the source string. */
        if ( (srcEnd = (char*)Memchr(srcMemory, '\0', SIZE_MAX)) != NULL )
        {
    /* Calculate the total size + 1 byte to include the terminating '\0' */
            srcLength = (UInt32)(srcEnd - srcMemory) + 1;
            Memcpy( destEnd, srcMemory, srcLength);
        }
    }
    return destMemory;
}

__EXTERN_C_END

