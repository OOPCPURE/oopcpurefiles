//------------------------------------------------------------------------------
/**
 * \file Memcmp.h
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

#ifndef MemcmpH
#define MemcmpH

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Optimized implementation of the memcmp algorithm.
 *
 * \param destMemory Pointer to the first memory block to be compared.
 * \param srcMemory Pointer to the second memory block to be compared.
 * \param lengthMemory Number of bytes to compare between the blocks.
 *
 * \return Returns an integer less than, equal to, or greater than zero if the first 
 * memory block is found, respectively, to be less than, to match, or be greater than 
 * the second memory block.
 *
 * \note Features a high-throughput execution model utilizing native CPU word sizes (word_t). 
 * The algorithm aligns the pointers to a word boundary to prevent unaligned memory access, 
 * processes large chunks using unrolled loops to maximize pipeline throughput and minimize 
 * branch mispredictions, and performs a byte-by-byte cleanup for any trailing segments.
 *
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 */
Int32  Memcmp(void *destMemory, void *srcMemory, UInt32 lengthMemory);

__EXTERN_C_END

#endif /* Memcmp.h */
