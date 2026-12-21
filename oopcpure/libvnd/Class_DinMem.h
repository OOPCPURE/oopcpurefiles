//------------------------------------------------------------------------------
/**
 * @file    Class_DinMem.h
 * @brief   DinMemClass -- OOPCpure bitmap (heap-less) dynamic memory manager.
 * @author  Celso de Oliveira <celso.olvra@oopcpure.com>, <talkwithus@oopcpure.com>
 * @version 1
 *
 * @par Origin
 * OOPCpure conversion of the legacy VNDBS @c DinMemManager (Celso de Oliveira,
 * M.Sc. dissertation, UFMG, 2012; @c Origin/projects/LibVnd/DinMemManager.{c,h}
 * kept verbatim as provenance). The 2012 source implemented a bitmap allocator whose
 * intent is preserved here (16-byte pages, header-before-data, overrun canary,
 * origin+owner tag, multi-instance handle registry) while every correctness and
 * portability defect it carried was fixed and proven by KATs (see
 * @c test/test_libvnd.c and the finding referenced in the changelog).
 *
 * @par Model
 * A genuine OOPCpure multi-instance class: each @c DinMemClass instance manages
 * one contiguous caller-supplied region. State lives entirely in the instance;
 * a small file-static registry (owner handles 1..15) lets @c DinMem_Owner()
 * recover the managing instance from a bare block pointer (needed by @c Free
 * and by use-after-free checks). The core is NOT internally locked -- callers
 * that share an instance across threads must provide mutual exclusion (the
 * RT-Thread heap backend does this, mirroring the system-heap wrappers).
 *
 * @par Memory layout (per managed region of @c regionLength bytes)
 * @verbatim
 *   [ page-control bitmap : ceil(P/8) bytes ][ data pages : P * 16 bytes ]
 * @endverbatim
 * A bitmap bit set to 1 means the page is FREE, 0 means ALLOCATED (LSB-first:
 * page @c i is bit @c (i&7) of byte @c (i>>3)).
 *
 * @par Block layout (a run of @c numPages contiguous pages)
 * @verbatim
 *   [ THeaderAllocStruct (6 B) ][ user data ][ padding + overrun canary ]
 * @endverbatim
 * The pointer returned to the user is @c page_start @c + @c sizeof(THeaderAllocStruct);
 * the header is therefore read at @c userPtr @c - @c sizeof(THeaderAllocStruct). The
 * last byte of the run always holds the overrun canary (@c DINMEM_OVERRUN).
 *
 * SPDX-License-Identifier: Zlib
 */
#ifndef Class_DinMemH
#define Class_DinMemH

/*---------------------------------------------------------------------------
 * The class stores caller-supplied instances (CALL_CREATE) and never uses
 * CALL_CREATE_ALLOC, so the default MALLOC_CLASS/FREE_CLASS (which pull in
 * <stdlib.h> and break the freestanding/zero-dep guarantee) are replaced by
 * inert stubs BEFORE including RFC_OOP_C.h (Rule 18).
 *-------------------------------------------------------------------------*/
#ifndef MALLOC_CLASS
#define MALLOC_CLASS(n)  ((void *)0)
#endif
#ifndef FREE_CLASS
#define FREE_CLASS(p)    ((void)(p))
#endif

#include "DataTypeLib.h"    /* LibVnd base: Int/UInt types, casts, Setmem/Memcpy */
#include "DinMemAbi.h"      /* curated on-block ABI: THeaderAllocStruct, TBlockAllocStruct,
                             * MEMORY_ALLOC/HEAP/CONTROL, DINMEMORY_OVERRUN_CONTROL,
                             * BUFFERALLOC_PAGELEN/BITSPERPAGE, MAX_HANDLES. Distilled
                             * from the 2012 design (verbatim source kept only in
                             * Origin/projects/LibVnd/DinMemManager.{c,h} as provenance). */

/*---------------------------------------------------------------------------
 * DataTypeLib.h and RFC_OOP_C.h both define the convenience macros setmem/
 * memset with different bodies. This class uses the LibVnd workers (Setmem,
 * Memcpy) directly and neither macro, so drop them before RFC_OOP_C.h to keep
 * the build warning-free (no -Wmacro-redefined / C4005).
 *-------------------------------------------------------------------------*/
#undef setmem
#undef memset

//------------------------------------------------------------------------------
/** @name Class metadata (Rule 16) @{ */
#define DinMemClass_VERSION        1   /**< layout version (>=1) */
#define DinMemClass_HISTORY_DEPTH  4   /**< event ring depth     */
#define DinMemClass_STACK_MAX 424     /**< worst-method stack, in bytes */
/** @} */

#include "RFC_OOP_C.h"     /* OOPCpure runtime + ExecManagerClass base */

__EXTERN_C

/*===========================================================================
 * On-block ABI -- REUSED from the curated header (DinMemAbi.h): THeaderAllocStruct,
 * TBlockAllocStruct, MEMORY_ALLOC/HEAP/CONTROL, DINMEMORY_OVERRUN_CONTROL,
 * DINMEMORY_HANDLES_MASK, BUFFERALLOC_PAGELEN/BITSPERPAGE and MAX_HANDLES all
 * come from there (the 2012 on-block design, byte-identical). The DINMEM_* names
 * below are thin OOPCpure-facing aliases onto those definitions, so the class
 * code reads clearly without redeclaring the ABI.
 *=========================================================================*/
#define DINMEM_PAGE_LEN        BUFFERALLOC_PAGELEN          /* 16   */
#define DINMEM_BITS_PER_BYTE   BUFFERALLOC_BITSPERPAGE      /* 8    */
#define DINMEM_OVERRUN         DINMEMORY_OVERRUN_CONTROL    /* 0x49 */
#define DINMEM_ORIGIN_ALLOC    MEMORY_ALLOC                 /* 0x50 */
#define DINMEM_ORIGIN_MASK     MEMORY_CONTROL               /* 0xF0 */
#define DINMEM_HANDLE_MASK     DINMEMORY_HANDLES_MASK       /* 0x0F */
#define DINMEM_MAX_HANDLES     MAX_HANDLES                  /* 16   */
/** @brief Size, in bytes, of the per-block header (THeaderAllocStruct, from the VND header). */
#define DINMEM_HEADER_SIZE     __UInt16(__SIZEOF_HEADERALLOC)

/*===========================================================================
 * DinMemClass -- one instance manages one contiguous region.
 *=========================================================================*/

/**
 * @class DinMemClass
 * @brief Bitmap dynamic-memory manager (multi-instance).
 */
/* OOPCPURE-CLASSIFY: CLASS -- STEP 2 state-as-first-parameter: the legacy
   VNDBS DinMemManager passed its manager struct to every allocator entry
   point. State object: one contiguous caller-supplied region -- the
   page-control bitmap, the data-page base, the page counts and the
   first-free cursor -- so a second region is a second instance, not a
   second global. File: Class_DinMem.{c,h}. */
/* OOPCPURE-REMEDIATE: D9 and D3 -- both applied and closed. D9: the legacy
   module reached libc through macros; every memory and string primitive is
   now LibVnd's own (zero-dependency on M3/M33). D3: the core is
   deliberately NOT internally locked and the header says so -- the lock
   lives in the backend that shares an instance across threads, the same
   choice as KHeapKernel, which is the concurrency contract stated rather
   than assumed. Defects outside the catalog were also fixed and are
   recorded in the changelog: the header offset, the partition arithmetic,
   the 32-bit pointer cast, and the odd-pointer guard that leaked a whole
   region when the bitmap size was odd. Reviewed 2026-08-16. */
/* OOPCPURE-VERIFY: KAT-PASSED -- test/build_test.bat 5529 passed 0 failed, secao DinMem (MSVC, 2026-08-14) */
DECLARE_CLASS(DinMem)
    //--------------------------------------------------------------------------
    UInt8 *  pageControl;    /**< bitmap base (== region start)            */
    UInt8 *  pageBuffer;     /**< first data page (== region + ctrl bytes) */
    UInt16   numPages;       /**< total data pages P                       */
    UInt16   numFreePages;   /**< pages currently free                     */
    UInt16   numCtrlBytes;   /**< bitmap size = ceil(P/8)                  */
    UInt16   lenPage;        /**< data-page size (== DINMEM_PAGE_LEN)      */
    UInt16   indexFirstFree; /**< first-free-page hint: a lower bound -- all
                              *   pages below it are allocated, so the free-page
                              *   search starts here (Alloc advances it, Free
                              *   retreats it). Avoids rescanning the allocated
                              *   prefix every allocation.                  */
    UInt8    dinHandle;      /**< owner handle in the registry (1..15)     */
END_CLASS(DinMem)

//------------------------------------------------------------------------------
/**
 * @brief Create a manager over a caller-supplied region.
 * @param _this        Instance storage (caller-owned).
 * @param region       Start of the contiguous region to manage.
 * @param regionLength Region size in bytes.
 * @return @c _this on success, or @c NULL (bad args / no free registry slot /
 *         region too small to hold even one page + its control bit).
 * @retval NULL  _this was NULL -- the ASSEST_Value guard rejected it.
 */
DECLARE_METHOD_CREATE(DinMem, void * region, UInt32 regionLength)
//------------------------------------------------------------------------------
/** @brief Reset (-> PREPARED). @param _this Manager. */
DECLARE_METHOD_VOID_LIFECYCLE(DinMem, Prepare)
//------------------------------------------------------------------------------
/** @brief Operational (-> RUNNING). @param _this Manager. */
DECLARE_METHOD_VOID_LIFECYCLE(DinMem, Run)
//------------------------------------------------------------------------------
/** @brief Teardown: releases the registry slot. @param _this Manager. */
DECLARE_METHOD_VOID_LIFECYCLE(DinMem, Destroy)

//------------------------------------------------------------------------------
/**
 * @brief Allocate a block of at least @c length bytes.
 * @param _this  Manager. @param length Requested payload size in bytes.
 * @return User pointer (payload start), or @c NULL if no run of contiguous
 *         free pages is large enough.
 * @retval NULL  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(void *, DinMem, Alloc, UInt32 length)
//------------------------------------------------------------------------------
/**
 * @brief Resize a block, preserving contents (grows in place when capacity
 *        already suffices; otherwise allocates, copies and frees the old block).
 * @param _this Manager. @param ptr Existing block (or @c NULL to allocate).
 *        @param newLength New payload size in bytes.
 * @return New user pointer, or @c NULL on failure (the old block is preserved).
 * @retval NULL  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(void *, DinMem, Realloc, void * ptr, UInt32 newLength)
//------------------------------------------------------------------------------
/**
 * @brief Free a block previously returned by this manager.
 * @param _this Manager. @param ptr Block to free.
 * @return @c true on success; @c false if @c ptr is not a live block of this
 *         manager (invalid header, wrong owner, or already freed -- the header
 *         is zeroed on free, so a use-after-free / double-free is rejected).
 * @retval false  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(UInt8, DinMem, Free, void * ptr)
//------------------------------------------------------------------------------
/**
 * @brief Report region totals in bytes.
 * @param _this Manager. @param total Out total data bytes (P*16); may be @c NULL.
 *        @param used Out bytes in allocated pages; may be @c NULL.
 *        @param freeBytes Out bytes in free pages; may be @c NULL.
 */
DECLARE_METHOD_VOID(DinMem, MemoryInfo, UInt32 * total, UInt32 * used, UInt32 * freeBytes)

//------------------------------------------------------------------------------
/**
 * @brief Recover the managing instance of a bare block pointer.
 * @param ptr        A user pointer previously returned by some @c DinMem_Alloc.
 * @param headerOut  Optional out: receives the validated block header.
 * @return The owning @c DinMemClass, or @c NULL if @c ptr is not a valid live
 *         bitmap block (bad alignment, wrong origin tag, broken canary, unknown
 *         handle, or geometry inconsistent with the owner).
 */
DinMemClass * DinMem_Owner(void * ptr, THeaderAllocStruct * headerOut);

/*===========================================================================
 * TBlockAllocStruct growable-buffer layer (the VND builder API -- TString/TList) in
 * OOPCpure form, layered on the corrected core. A TBlockAllocStruct (from the VND
 * header) tracks a growing @c data buffer: @c control tags whether the block
 * struct itself is a managed allocation (@c MEMORY_ALLOC) or caller-owned
 * (@c MEMORY_HEAP); @c dataLength is the used length.
 *=========================================================================*/

//------------------------------------------------------------------------------
/**
 * @brief Ensure @c blockAlloc->data has capacity for at least @c length bytes,
 *        allocating or growing it as needed (was @c DinMemoryManagerDinBlockAlloc).
 * @param _this      Manager. @param blockAlloc Block, or @c NULL to allocate a
 *        new TBlockAllocStruct from this manager. @param length Required capacity.
 * @return The block (existing or new), or @c NULL on failure.
 * @retval NULL  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(TBlockAllocStruct *, DinMem, BlockAlloc, TBlockAllocStruct * blockAlloc, UInt32 length)
//------------------------------------------------------------------------------
/**
 * @brief Append @c length bytes of @c data to a growable block, growing it as
 *        needed (was @c DinMemoryManagerDinDataAlloc).
 * @param _this Manager. @param blockAlloc In/out block handle (may point to
 *        @c NULL to create one). @param data Bytes to append. @param length Count.
 * @return The block, or @c NULL on failure.
 * @retval NULL  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(TBlockAllocStruct *, DinMem, DataAlloc, TBlockAllocStruct ** blockAlloc, void * data, UInt32 length)

//------------------------------------------------------------------------------
/**
 * @brief Append @c length bytes of @c value to @c blockAlloc->data, growing the
 *        buffer if needed (was @c DinMemoryManagerAddData). Recovers the owning
 *        manager from the block, so it takes no @c _this (R4-style free function).
 * @return The (possibly new) data pointer, or @c NULL on failure.
 */
void * DinMem_AddData(TBlockAllocStruct * blockAlloc, void * value, UInt32 length);
//------------------------------------------------------------------------------
/**
 * @brief Reset @c blockAlloc to empty, then set its content to @c value/@c length
 *        (was @c SetDinMemoryAlloc). Free function.
 */
void DinMem_SetData(TBlockAllocStruct * blockAlloc, void * value, UInt32 length);
//------------------------------------------------------------------------------
/**
 * @brief Free the block's @c data and, if the block itself is a managed
 *        allocation (@c control == @c MEMORY_ALLOC), the block too; otherwise
 *        the caller-owned block struct is just zeroed (was
 *        @c DinMemoryManagerFreeBlockAlloc). Free function.
 * @return @c true on success; @c false on an invalid block.
 */
UInt8 DinMem_FreeBlock(TBlockAllocStruct * blockAlloc);

__EXTERN_C_END

#endif /* Class_DinMemH */
