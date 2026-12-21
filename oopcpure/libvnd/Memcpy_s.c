/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Memcpy.h"
#include "Memcpy_s.h"

//--------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

__errno_t Memcpy_s( void * destMemory, UInt32 destMemoryMaxSize, void * srcMemory, UInt32 lengthMemory )
{
    if ( ( !destMemory || !srcMemory || !lengthMemory )  ||
         ( CHECK_RSIZE(destMemoryMaxSize) || CHECK_RSIZE(lengthMemory) )  ||
         ( lengthMemory > destMemoryMaxSize )  )
    {
        return(-1);
    }

    // Normal return path
    Memcpy(destMemory, srcMemory, lengthMemory);

    return(0);
}

__EXTERN_C_END

