//------------------------------------------------------------------------------
/**
 * \file Strstr.h
 * \author Celso de Oliveira
 * \date 2026
 * \bug No known bugs.
 * \brief Freestanding strstr primitive for the LibVnd CRT string set.
 * \note Added to complete the freestanding string primitives so a no-CRT build
 *       (e.g. the RT-Thread OOPCpure PoC) can route ALL string handling to LibVnd.
 *       Implemented on top of the existing Strlen + Memmem primitives.
 */

/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#ifndef StrstrH
#define StrstrH

#include "DataTypeLib.h"

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Locate the first occurrence of substring \p needleMemory in \p hayStackMemory.
 * \param hayStackMemory NUL-terminated string to be searched.
 * \param needleMemory   NUL-terminated substring to search for.
 * \return Pointer to the first occurrence, \p hayStackMemory if \p needleMemory is
 *         empty, or NULL if the substring is not found.
 */
char* Strstr(char* hayStackMemory, char* needleMemory);

__EXTERN_C_END

#endif /* Strstr.h */
