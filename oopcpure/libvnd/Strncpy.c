/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Strncpy.h"

//------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

char* Strncpy(char* destMemory, char* srcMemory, UInt32 count)
{
    UInt32 index = 0u;

    /* FAST-PATH: nothing to do on a null destination. */
    if (destMemory == NULL)
    {
        return (destMemory);
    }

    /* Copy source bytes until its terminator or `count` is reached. */
    while ((index < count) && (srcMemory != NULL) && (srcMemory[index] != '\0'))
    {
        destMemory[index] = srcMemory[index];
        index++;
    }

    /* Pad the remaining destination bytes with NUL (standard strncpy). */
    while (index < count)
    {
        destMemory[index] = '\0';
        index++;
    }

    return (destMemory);
}

__EXTERN_C_END
