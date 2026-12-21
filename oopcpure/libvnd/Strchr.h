//------------------------------------------------------------------------------
/**
 * \file Strchr.h
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 * \brief High-performance memory manipulation primitives optimized for CPU alignment.
 * \note This implementation focuses on low-level optimizations (word chunks, loop unrolling, 
 * and bitwise detection), providing maximum throughput for intensive data state modifications 
 * within the VNDBS metaheuristic framework.
 */
/* Optimized memory function.
   Copyright (c) 2018 Arm Ltd.  All rights reserved.

   SPDX-License-Identifier: BSD-3-Clause

   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions
   are met:
   1. Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
   2. Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.
   3. The name of the company may not be used to endorse or promote
      products derived from this software without specific prior written
      permission.

   THIS SOFTWARE IS PROVIDED BY ARM LTD ``AS IS'' AND ANY EXPRESS OR IMPLIED
   WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
   MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
   IN NO EVENT SHALL ARM LTD BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
   SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED
   TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
   PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
   LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
   NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
   SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. 
*/

#ifndef StrchrH
#define StrchrH

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief High-throughput string character locator utilizing parallel word-aligned detection.
 *
 * \param destMemory Pointer to the null-terminated string to be searched.
 * \param character The target byte (passed as UInt8) to locate within the string.
 *
 * \return A pointer to the first occurrence of the target character in the string,
 * or NULL if the character is not found before the terminating null byte.
 *
 * \note This algorithm eschews traditional byte-by-byte scanning in favor of a
 * bus-saturating architecture. It aligns the pointer to the native CPU word boundary
 * and utilizes bitwise mathematics (Mycroft's zero-byte detection equation) to scan
 * for both the target character and the null terminator simultaneously across full
 * CPU registers, drastically minimizing branch mispredictions and latency.
 *
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 */
char* Strchr(char* destMemory, UInt8 character);

__EXTERN_C_END

#endif /* Strchr.h */
