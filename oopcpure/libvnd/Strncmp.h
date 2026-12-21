//------------------------------------------------------------------------------
/**
 * \file Strncmp.h
 * \author Celso de Oliveira
 * \date 2026
 * \bug No known bugs.
 * \brief Freestanding strncmp primitive for the LibVnd CRT string set.
 * \note Added to complete the freestanding string primitives so a no-CRT build
 *       (e.g. the RT-Thread OOPCpure PoC) can route ALL string handling to LibVnd.
 */

/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#ifndef StrncmpH
#define StrncmpH

#include "DataTypeLib.h"

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Compare at most \p count bytes of two NUL-terminated strings.
 * \param leftMemory  Pointer to the first NUL-terminated string.
 * \param rightMemory Pointer to the second NUL-terminated string.
 * \param count       Maximum number of bytes to compare.
 * \return A value <0, 0 or >0 (as strncmp); 0 when \p count is 0.
 */
Int32 Strncmp(char* leftMemory, char* rightMemory, UInt32 count);

__EXTERN_C_END

#endif /* Strncmp.h */
