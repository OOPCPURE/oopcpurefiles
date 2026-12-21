/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Strcmp.h"

//------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

Int32 Strcmp(char* leftMemory, char* rightMemory)
{
    UInt8* left  = (UInt8*)leftMemory;
    UInt8* right = (UInt8*)rightMemory;

    /* FAST-PATH: identical pointers (incl. both NULL) compare equal. */
    if (left == right)
    {
        return (0);
    }

    /* Advance while bytes match and the left string has not ended. */
    while ((*left != (UInt8)'\0') && (*left == *right))
    {
        left++;
        right++;
    }

    return ((Int32)(*left) - (Int32)(*right));
}

__EXTERN_C_END
