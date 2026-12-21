//------------------------------------------------------------------------------
/**
 * \file Strcat_s.h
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

#ifndef Strcat_sH
#define Strcat_sH

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Secure, bounds-checked string concatenation with high-throughput block copying.
 *
 * \param destMemory Pointer to the destination string buffer. This buffer must contain a valid, null-terminated string.
 * \param destMemoryLengthMax The total maximum capacity of the destination buffer in bytes, including the space for the final '\0'.
 * \param srcMemory Pointer to the source string to be appended.
 *
 * \return Returns 0 upon successful concatenation. Returns a non-zero error code (__errno_t, e.g., EINVAL, ERANGE)
 * if parameters are null, pointers overlap, the destination is not null-terminated, or if destMemoryLengthMax is too small.
 *
 * \note This implementation bridges strict bounds-checking safety with high-performance execution.
 * Before any memory mutation occurs, it validates boundaries using O(N) word-aligned zero-byte detection (Memchr).
 * The concatenation phase continues to utilize the loop-unrolled, bus-saturating architecture of our inline Memcpy kernel,
 * ensuring robust defense against buffer overflows without the traditional performance penalties.
 *
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 */
__errno_t Strcat_s(char* destMemory, UInt32 destMemoryLengthMax, char* srcMemory);

__EXTERN_C_END

#endif /* Strcat_s.h */
