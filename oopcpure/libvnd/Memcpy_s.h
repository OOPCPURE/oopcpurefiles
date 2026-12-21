//------------------------------------------------------------------------------
/**
 * \file Memcpy_s.h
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

#ifndef Memcpy_sH
#define Memcpy_sH

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

//------------------------------------------------------------------------------
/**
 * \brief Secure and optimized implementation of the Memcpy_s algorithm.
 *
 * \param destMemory Pointer to the destination buffer where the content is to be copied.
 * \param destMemoryMaxSize Maximum size of the destination buffer in bytes.
 * \param srcMemory Pointer to the source of data to be copied.
 * \param lengthMemory Number of bytes to copy from source to destination.
 *
 * \return An error status code (__errno_t). Returns zero on success, or a non-zero
 * error code indicating runtime-constraint violations (e.g., null pointers,
 * insufficient destination capacity, or memory overlap).
 *
 * \note Enforces strict bounds checking and memory safety constraints before execution.
 * If a runtime violation occurs, the destination buffer is safely cleared up to
 * destMemoryMaxSize to prevent partial data corruption. Upon validation, features a
 * three-phase optimized execution model: dynamic CPU word alignment, unrolled loop
 * processing using native registers, and trailing byte cleanup.
 *
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 */
__errno_t Memcpy_s(void * destMemory, UInt32 destMemoryMaxSize, void* srcMemory, UInt32 lengthMemory);

#endif /* Memcpy_s.h */
