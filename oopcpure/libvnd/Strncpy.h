//------------------------------------------------------------------------------
/**
 * \file Strncpy.h
 * \author Celso de Oliveira
 * \date 2026
 * \bug No known bugs.
 * \brief Freestanding strncpy primitive for the LibVnd CRT string set.
 * \note Added to complete the freestanding string primitives so a no-CRT build
 *       (e.g. the RT-Thread OOPCpure PoC) can route ALL string handling to LibVnd.
 */

/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#ifndef StrncpyH
#define StrncpyH

#include "DataTypeLib.h"

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Copy at most \p count bytes of \p srcMemory into \p destMemory.
 * \param destMemory Destination buffer of at least \p count bytes.
 * \param srcMemory  Source NUL-terminated string.
 * \param count      Number of bytes of the destination to write.
 * \return \p destMemory.
 * \note Standard strncpy semantics: if \p srcMemory is shorter than \p count the
 *       remainder of \p destMemory is padded with NUL; if it is longer, the copy
 *       is NOT NUL-terminated.
 */
char* Strncpy(char* destMemory, char* srcMemory, UInt32 count);

__EXTERN_C_END

#endif /* Strncpy.h */
