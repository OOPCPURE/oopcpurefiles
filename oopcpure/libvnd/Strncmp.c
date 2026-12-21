/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Strncmp.h"

//------------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

Int32 Strncmp(char* leftMemory, char* rightMemory, UInt32 count)
{
    UInt8* left  = (UInt8*)leftMemory;
    UInt8* right = (UInt8*)rightMemory;

    /* FAST-PATH: nothing to compare. */
    if (count == 0u)
    {
        return (0);
    }

    /* Compare up to `count` bytes; stop early on a difference or a terminator.
       The final pair (count == 1) is compared by the return expression below. */
    while ((count > 1u) && (*left != (UInt8)'\0') && (*left == *right))
    {
        left++;
        right++;
        count--;
    }

    return ((Int32)(*left) - (Int32)(*right));
}

__EXTERN_C_END
