/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#include "DataTypeLib.h"
#include "Setmem_s.h"
#include "SetmemType.h"

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

// =========================================================================
//Declaration of(Signed) Integer Functions
// =========================================================================
DEFINE_SETMEM_FUNC(Int8, Int8)
DEFINE_SETMEM_FUNC(Int16, Int16)
DEFINE_SETMEM_FUNC(Int32, Int32)
DEFINE_SETMEM_FUNC(Int64, Int64)
#if defined(__SIZEOF_INT128__)
DEFINE_SETMEM_FUNC(Int128, Int128)
#endif

// =========================================================================
//Declaration of(Unsigned) Integer Functions
// =========================================================================
DEFINE_SETMEM_FUNC(UInt8, UInt8)
DEFINE_SETMEM_FUNC(UInt16, UInt16)
DEFINE_SETMEM_FUNC(UInt32, UInt32)
DEFINE_SETMEM_FUNC(UInt64, UInt64)
#if defined(__SIZEOF_INT128__)
DEFINE_SETMEM_FUNC(UInt128, UInt128)
#endif
// =========================================================================
// Floating-Point Function Declaration
// =========================================================================
DEFINE_SETMEM_FUNC(Float32, Float32)
DEFINE_SETMEM_FUNC(Float64, Float64)

#if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
DEFINE_SETMEM_FUNC(Float80, Float80)  // Normalmente mapeado para 'long double' em x86
#endif

#if defined(__INTEL_COMPILER)
    DEFINE_SETMEM_FUNC(Float128, Float128) // Normalmente mapeado para '__float128' (quadmath)
#else
    #if defined(__SIZEOF_FLOAT128__)
        DEFINE_SETMEM_FUNC(Float128, Float128) // Normalmente mapeado para '__float128' (quadmath)
    #else
        #if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 113)
            DEFINE_SETMEM_FUNC(Float128, Float128) // Normalmente mapeado para '__float128' (quadmath)
        #endif
    #endif
#endif

__EXTERN_C_END

