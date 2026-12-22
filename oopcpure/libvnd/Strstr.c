/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Strlen.h"
#include "Memmem.h"
#include "Strstr.h"

//------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

char* Strstr(char* hayStackMemory, char* needleMemory)
{
    UInt32 hayStackLength;
    UInt32 needleLength;

    /* FAST-PATH: null haystack -> not found; null/empty needle -> haystack. */
    if (hayStackMemory == NULL)
    {
        return (NULL);
    }
    if (needleMemory == NULL)
    {
        return (hayStackMemory);
    }

    needleLength = Strlen(needleMemory);
    if (needleLength == 0u)
    {
        return (hayStackMemory);
    }

    hayStackLength = Strlen(hayStackMemory);
    if (needleLength > hayStackLength)
    {
        return (NULL);
    }

    /* Delegate the search to the library's own substring primitive. */
    return ((char*)Memmem(hayStackMemory, hayStackLength, needleMemory, needleLength));
}

__EXTERN_C_END
