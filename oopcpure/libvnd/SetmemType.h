//------------------------------------------------------------------------------
/**
 * \file SetmemType.h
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

#ifndef SetmemTypeH
#define SetmemTypeH

/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C


#ifdef DOXYGEN_SHOULD_SKIP_THIS
//------------------------------------------------------------------------------
/**
 * \brief Type-safe memory initialization for strongly-typed arrays.
 *
 * \param destMemory Pointer to the destination buffer where the array memory will be set.
 * \param elementCount Total number of elements (not bytes) to be initialized.
 * \param tokenValue The strongly-typed value (e.g., Int32, Float64) used to fill the memory block.
 *
 * \return A pointer to the destination memory block (destMemory).
 *
 * \note This function acts as a type-safe interface mapped to the high-performance
 * Setmem_s core. It dynamically converts the element count to a byte span and utilizes
 * the stack to pass the exact binary representation of the target type. It natively
 * supports exponential block-doubling for complex types (like Float80 or Int128),
 * ensuring maximal CPU bus throughput during massive matrix resets.
 *
 * \author Celso de Oliveira
 * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
 * \date March 2012
 * \bug No known bugs.
 */
void* Setmem_[dataType](void* destMemory, UInt32 elementCount, [dataType] tokenValue);
#endif /* DOXYGEN_SHOULD_SKIP_THIS */

    /**
  * \brief Generates a type-safe function prototype for memory initialization.
  *
  * \param TYPE_NAME The suffix identifier for the generated function (e.g., Int32, Float64).
  * \param C_TYPE The underlying standard C data type mapped to this function.
  *
  * \return This macro does not return a value at runtime; it generates a function declaration.
  *
  * \note This macro provides a zero-cost abstraction layer for the OOPCpure library.
  * It enforces static type safety (Type Safety) at compile time by generating specific
  * prototypes like 'void * Setmem_Int32(void * destMemory, UInt32 elementCount, Int32 tokenValue);'.
  * This prevents implicit casting errors during the massive state resets required by
  * heuristic search algorithms.
  *
  * \author Celso de Oliveira
  * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
  * \date March 2012
  * \bug No known bugs.
  */
#define DECLARE_SETMEM_FUNC(TYPE_NAME, C_TYPE) \
    void * Setmem_##TYPE_NAME(void * destMemory, UInt32 elementCount, C_TYPE tokenValue);

    //--------------------------------------------------------------------------
    /**
   * \brief Generates the concrete implementation of a type-safe memory initialization function.
   *
   * \param TYPE_NAME The suffix identifier matching the declared function.
   * \param C_TYPE The underlying standard C data type.
   *
   * \return This macro does not return a value at runtime; it generates the function body.
   *
   * \note This macro constructs a highly optimized wrapper around the core Setmem_s function.
   * It automatically calculates the correct byte span by multiplying 'elementCount' by
   * 'sizeof(C_TYPE)'. By passing the tokenValue by reference directly from the stack
   * (&tokenValue), it ensures that the exponential block-doubling heuristic in Setmem_s
   * can natively process arbitrary data widths (up to 128-bit) without code duplication.
   *
   * \author Celso de Oliveira
   * \par Origin: VNDBS metaheuristic (C. de Oliveira, M.Sc. dissertation, UFMG, 2012).
   * \date March 2012
   * \bug No known bugs.
   */
#define DEFINE_SETMEM_FUNC(TYPE_NAME, C_TYPE) \
void * Setmem_##TYPE_NAME(void * destMemory, UInt32 elementCount, C_TYPE tokenValue) \
{ \
    if (!elementCount || !destMemory) return destMemory; \
    return Setmem_s(destMemory, elementCount * sizeof(C_TYPE), (void *)&tokenValue, sizeof(C_TYPE)); \
}


/* * Declaration macro: Generates the function prototype in the header file.
* The 'elementCount' parameter represents the number of items, not bytes.
*/
#define DECLARE_SETMEM_FUNC(TYPE_NAME, C_TYPE) \
    /** \brief Type-safe Setmem for TYPE_NAME arrays */ \
    void * Setmem_##TYPE_NAME(void * destMemory, UInt32 elementCount, C_TYPE tokenValue);

__EXTERN_C_END

#endif /* SetmemType.h */
