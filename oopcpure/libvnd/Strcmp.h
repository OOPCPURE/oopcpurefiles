//------------------------------------------------------------------------------
/**
 * \file Strcmp.h
 * \author Celso de Oliveira
 * \date 2026
 * \bug No known bugs.
 * \brief Freestanding strcmp primitive for the LibVnd CRT string set.
 * \note Added to complete the freestanding string primitives so a no-CRT build
 *       (e.g. the RT-Thread OOPCpure PoC) can route ALL string handling to LibVnd
 *       via FreestandingCrt.c, with no dependency on a hosted C runtime.
 */

/*
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira.
 * Author's work, published in the author's M.Sc. dissertation (UFMG, 2012).
 * zlib license: provided 'as-is'; do not misrepresent the origin; keep this notice.
 */
#ifndef StrcmpH
#define StrcmpH

#include "DataTypeLib.h"

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Lexicographically compare two NUL-terminated strings (as unsigned char).
 * \param leftMemory  Pointer to the first NUL-terminated string.
 * \param rightMemory Pointer to the second NUL-terminated string.
 * \return A value <0, 0 or >0 when leftMemory is found, respectively, to be less
 *         than, equal to, or greater than rightMemory.
 */
Int32 Strcmp(char* leftMemory, char* rightMemory);

__EXTERN_C_END

#endif /* Strcmp.h */
