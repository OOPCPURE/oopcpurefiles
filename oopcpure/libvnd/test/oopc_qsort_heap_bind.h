//------------------------------------------------------------------------------
/**
 * @file    oopc_qsort_heap_bind.h
 * @brief   Rule 18 heap binding for the QuickSort KAT.
 *
 * Force-included (cl /FI) ONLY when compiling @c Class_QuickSort.c, so that its
 * pivot-scratch allocation (@c MALLOC_CLASS / @c FREE_CLASS) is routed onto a
 * LibVnd @c Class_DinMem arena instead of pulling in @c <stdlib.h>. This keeps
 * the freestanding/zero-libc posture of the library and dogfoods the OOPCpure
 * bitmap allocator: the converted QuickSort allocates from the converted DinMem.
 *
 * The backing arena and the two wrappers below are defined in the harness
 * (@c test/test_libvnd.c). Declared here with plain C types so the header is
 * self-contained regardless of include order under @c /FI (it lands before any
 * other include, so no LibVnd typedef is available yet).
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 */
#ifndef OOPC_QSORT_HEAP_BIND_H
#define OOPC_QSORT_HEAP_BIND_H

//------------------------------------------------------------------------------
/** @brief Allocate @p numBytes from the KAT DinMem arena (lazy-created). */
void * KatHeapAlloc(unsigned long numBytes);

//------------------------------------------------------------------------------
/** @brief Return a block previously handed out by KatHeapAlloc(). */
void   KatHeapFree(void * ptr);

#define MALLOC_CLASS(numBytes)  KatHeapAlloc((unsigned long)(numBytes))
#define FREE_CLASS(ptr)         KatHeapFree((void *)(ptr))

#endif /* OOPC_QSORT_HEAP_BIND_H */
