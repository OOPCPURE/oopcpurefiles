/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Strcpy.h"

//------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

char* Strcpy(char* destMemory, char* srcMemory)
{
    char* dest = destMemory;

    /* FAST-PATH: nothing to do on a null operand. */
    if ((destMemory == NULL) || (srcMemory == NULL))
    {
        return (destMemory);
    }

    /* Copy bytes including the terminating NUL. */
    while ((*dest = *srcMemory) != '\0')
    {
        dest++;
        srcMemory++;
    }

    return (destMemory);
}

__EXTERN_C_END
