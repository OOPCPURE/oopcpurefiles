/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memchr.h"
#include "Strlen.h"

//------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

UInt32 Strlen(char* destMemory)
{
    char* destEnd;
    UInt32 destLength;

    /* FAST-PATH: Return immediately if the source is null or empty */
    if ( !destMemory)
    {
        return(0);
    }

    /* PHASE 1: Ultra-fast location of the destination string's end. */
    
    if ( (destEnd = (char*)Memchr(destMemory, '\0', SIZE_MAX )) != NULL )
    {
        destLength = (UInt32)(destEnd - destMemory);
    }else
    {
        /* No terminator found within the searched span: return the
           sentinel (defensive; unreachable for a valid C string). */
        destLength = (UInt32)SIZE_MAX;
    }


    return(destLength);
}

__EXTERN_C_END
