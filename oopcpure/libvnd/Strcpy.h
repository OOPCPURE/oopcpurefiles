//------------------------------------------------------------------------------
/**
 * \file Strcpy.h
 * \author Celso de Oliveira
 * \date 2026
 * \bug No known bugs.
 * \brief Freestanding strcpy primitive for the LibVnd CRT string set.
 * \note Added to complete the freestanding string primitives so a no-CRT build
 *       (e.g. the RT-Thread OOPCpure PoC) can route ALL string handling to LibVnd.
 */

/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#ifndef StrcpyH
#define StrcpyH

#include "DataTypeLib.h"

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Copy the NUL-terminated string \p srcMemory into \p destMemory.
 * \param destMemory Destination buffer (must hold Strlen(src)+1 bytes).
 * \param srcMemory  Source NUL-terminated string.
 * \return \p destMemory.
 */
char* Strcpy(char* destMemory, char* srcMemory);

__EXTERN_C_END

#endif /* Strcpy.h */
