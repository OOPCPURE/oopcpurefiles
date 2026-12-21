//------------------------------------------------------------------------------
/**
 * \file Setmem_s.h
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

#ifndef Setmem_sH
#define Setmem_sH

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Secure and advanced memory initialization with arbitrary pattern lengths.
 *
 * \param destMemory Pointer to the destination buffer where the memory will be set.
 * \param lengthMemory Total number of bytes to be initialized.
 * \param tokenValue Pointer to the byte pattern array used for initialization.
 * \param tokenValueLength The length of the token pattern in bytes.
 *
 * \return A pointer to the destination memory block (destMemory).
 *
 * \note This function provides high-performance pattern filling. It actively tracks
 * the pattern index while dynamically aligning the destination pointer to the CPU word boundary.
 * For patterns that divide evenly into the CPU word size (e.g., 2-byte or 4-byte tokens),
 * it synthesizes a native register word and utilizes unrolled block loops. For arbitrary
 * pattern lengths, it employs an exponential block-doubling heuristic via Memcpy, ensuring
 * maximal bus throughput. Partial token writes at the tail are intrinsically supported.
 *
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 */
void* Setmem_s(void* destMemory, UInt32 lengthMemory, void* tokenValue, UInt16 tokenValueLength);

__EXTERN_C_END

#endif /* Setmem_s.h */
