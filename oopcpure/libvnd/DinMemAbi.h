//------------------------------------------------------------------------------
/**
 * @file    DinMemAbi.h
 * @brief   DinMem on-block ABI -- the packed layouts and tag/geometry constants
 *          shared by the OOPCpure @c Class_DinMem allocator and its callers.
 * @author  Celso de Oliveira <celso.olvra@oopcpure.com>, <talkwithus@oopcpure.com>
 *
 * @par Origin / Authorship
 * Curated OOPCpure ABI header carrying ONLY the definitions the converted
 * @c Class_DinMem actually consumes, distilled from the author's 2012 bitmap
 * memory manager (Celso de Oliveira, M.Sc. dissertation, UFMG). The verbatim
 * 2012 header/implementation (@c DinMemManager.{c,h}) is retained under
 * @c Origin/projects/LibVnd/ purely as provenance (not built). Values are kept
 * byte-identical to that source so the on-block layout is unchanged:
 *   - @c THeaderAllocStruct = 6 bytes (startPage:2, numPages:2, pageType:1, overRun:1)
 *   - @c MEMORY_ALLOC=0x50, @c MEMORY_HEAP=0xA0, @c MEMORY_CONTROL=0xF0
 *   - @c DINMEMORY_OVERRUN_CONTROL=0x49, @c DINMEMORY_HANDLES_MASK=0x0F
 *   - @c BUFFERALLOC_PAGELEN=16, @c BUFFERALLOC_BITSPERPAGE=8, @c MAX_HANDLES=16
 *
 * @note Include AFTER @c DataTypeLib.h -- this header relies on the base integer
 *       types, the @c __UInt8/__Int16 casts and the @c BITn flag macros.
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2012-2026 Celso de Oliveira / OOPCpure Laboratories Inc.
 * Author's work, first published in the author's M.Sc. dissertation (UFMG, 2012).
 */
#ifndef DinMemAbiH
#define DinMemAbiH

/* ** BEFORE the `#pragma pack`, and the order is NOT style: inside the packed
   scope, EVERY struct declared by the headers pulled in would come out with
   2-byte alignment -- including the runtime ones, ExecManagerClass among them.
   The layout of the whole rest of the project would change in silence, out of
   an ABI header nobody would suspect. The include comes first; the pragma
   closes afterwards, over the two structs it exists to govern. */
#include "RFC_OOP_C.h"

__EXTERN_C
#pragma pack(push, 2)

//------------------------------------------------------------------------------
/**
 * @brief Per-block header stored immediately before the user data of a run.
 * @note  Packed to 2 bytes -> exactly 6 bytes on every target (the on-block ABI).
 */
DECLARE_STRUCT(THeaderAlloc)
    //--------------------------------------------------------------------------
    UInt16  startPage;   /**< first page index of the run           */
    UInt16  numPages;    /**< number of contiguous pages in the run */
    UInt8   pageType;    /**< origin tag (MEMORY_ALLOC) | owner handle */
    UInt8   overRun;     /**< trailing overrun canary value         */
END_STRUCT(THeaderAlloc)

//------------------------------------------------------------------------------
/**
 * @brief Growable-buffer descriptor for the DinMem builder layer.
 */
DECLARE_STRUCT(TBlockAlloc)
    //--------------------------------------------------------------------------
    UInt8   control;     /**< origin control byte (e.g. MEMORY_HEAP) */
    UInt8   alignByte;   /**< reserved for 2-byte alignment          */
    UInt16  dataLength;  /**< current payload length in bytes        */
    void *  data;        /**< payload pointer (DinMem-owned)         */
END_STRUCT(TBlockAlloc)

#pragma pack(pop)

//------------------------------------------------------------------------------
/** @brief Size, in bytes, of the per-block header (6). */
#define __SIZEOF_HEADERALLOC       __Int16(sizeof(THeaderAllocStruct))

//------------------------------------------------------------------------------
/** @name Page geometry @{ */
#define BUFFERALLOC_BITSPERPAGE    __UInt8(8)    /**< bits per bitmap byte */
#define BUFFERALLOC_PAGELEN        __UInt8(16)   /**< data-page size (B)    */
/** @} */

/** @name Origin/owner tag and masks (pageType / control byte) @{ */
#define MEMORY_ALLOC               (BIT4|BIT6)             /**< 0x50 */
#define MEMORY_HEAP                (BIT5|BIT7)             /**< 0xA0 */
#define MEMORY_CONTROL             (MEMORY_ALLOC|MEMORY_HEAP) /**< 0xF0 */
#define DINMEMORY_HANDLES_MASK     (0X0F)                  /**< owner handle mask */
#define MAX_HANDLES                16                      /**< registry size     */
/** @} */

/** @brief Trailing overrun canary written at the end of every run (0x49). */
#define DINMEMORY_OVERRUN_CONTROL  (BIT0|BIT3|BIT6)

__EXTERN_C_END

#endif /* DinMemAbiH */
