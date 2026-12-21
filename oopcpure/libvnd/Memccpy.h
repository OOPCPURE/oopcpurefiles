//------------------------------------------------------------------------------
/**
 * \file Memccpy.h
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

#ifndef MemccpyH
#define MemccpyH

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Optimized implementation of the memccpy algorithm.
 *
 * \param destMemory Pointer to the destination buffer where the content is to be copied.
 * \param srcMemory Pointer to the source of data to be copied.
 * \param endToken The character byte that triggers copy truncation upon its first occurrence.
 * \param lengthMemory Maximum number of bytes to copy from source to destination.
 *
 * \return Returns a pointer to the byte immediately following the endToken in the
 * destination buffer, or NULL if the token was not found within the specified lengthMemory.
 *
 * \note Features a high-throughput execution model utilizing native CPU word sizes (word_t).
 * The algorithm aligns the pointers to a word boundary, processes large chunks using unrolled
 * loops fused with bitwise token detection (Mycroft's equation) to maximize pipeline throughput,
 * and performs a precise byte-by-byte cleanup. It automatically redirects to a pre-scan
 * backward-copying routine (MemccpyStartFinish) if a forward memory overlap is detected,
 * ensuring POSIX-compliant safe truncation.
 *
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 */
void* Memccpy(void* destMemory, void* srcMemory, UInt8 endToken, UInt32 lengthMemory);

__EXTERN_C_END

#endif /* Memccpy.h */
