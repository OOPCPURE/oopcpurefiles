/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memchr.h"
#include "Strlen.h"
#include "Strchr.h"

//------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

char *  Strchr( char* destMemory, UInt8 character )
{
    UInt32 destLength;

    /* FAST-PATH: Return immediately if the source is null */
    if (!destMemory)
    {
        return(NULL);
    }

    /* Bound the search to the string length + 1, so the scan stops at the
       terminator (which strchr may also legitimately match when character
       == '\0'). Memchr already returns the pointer to the found byte. */
    destLength = Strlen(destMemory);
    return (char*)Memchr(destMemory, character, destLength + 1);
}

__EXTERN_C_END
