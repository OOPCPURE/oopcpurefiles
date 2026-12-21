//------------------------------------------------------------------------------
/**
 * @file    Class_DinMem.c
 * @brief   OOPCpure bitmap (heap-less) dynamic memory manager -- implementation.
 * @author  Celso de Oliveira <celso.olvra@oopcpure.com>, <talkwithus@oopcpure.com>
 *
 * @par Origin
 * OOPCpure conversion of the legacy VNDBS @c DinMemManager (UFMG, 2012). The
 * 2012 design intent is preserved; the correctness/portability defects it
 * carried were fixed (single header-before-data convention, @c uintptr_t
 * pointer arithmetic, correct bitmap sizing and region partition, zero libc
 * dependency) and are covered by KATs in @c test/test_libvnd.c.
 *
 * @par Concurrency
 * The core is not internally locked. A single instance shared across threads
 * requires external mutual exclusion (provided by the RT-Thread heap backend).
 *
 * SPDX-License-Identifier: Zlib
 */
#include "Class_DinMem.h"   /* Rule 17 */
#include "Memcpy.h"         /* LibVnd Memcpy (memmove-safe) */
#include "Setmem.h"         /* LibVnd Setmem */

__EXTERN_C

CREATE_CLASS(DinMem)

/*===========================================================================
 * Owner registry -- lets DinMem_Owner() recover the managing instance from a
 * bare block pointer via the handle stored in the block header. Handle 0 is
 * reserved as "none"; slots 1..15 are usable.
 *=========================================================================*/
static DinMemClass * gDinRegistry[DINMEM_MAX_HANDLES];

/*===========================================================================
 * Bitmap helpers (operate on the raw control array, LSB-first; bit 1 = free).
 *=========================================================================*/

//------------------------------------------------------------------------------
/** @brief Non-zero when page @c index is free. */
static UInt8 DinBitIsFree(const UInt8 * pageControl, UInt16 index)
{
    return((UInt8)((pageControl[index >> 3] >> (index & 7U)) & 1U));
}

//------------------------------------------------------------------------------
/** @brief Mark page @c index allocated (clear bit). */
static void DinBitSetUsed(UInt8 * pageControl, UInt16 index)
{
    pageControl[index >> 3] &= (UInt8)(~(1U << (index & 7U)));
}

//------------------------------------------------------------------------------
/** @brief Mark page @c index free (set bit). */
static void DinBitSetFree(UInt8 * pageControl, UInt16 index)
{
    pageControl[index >> 3] |= (UInt8)(1U << (index & 7U));
}

/*===========================================================================
 * Lifecycle.
 *=========================================================================*/

//------------------------------------------------------------------------------
METHOD_CREATE(DinMem, void * region, UInt32 regionLength)
{
    UInt8 * bytes;
    UInt32  numMaxPages;
    UInt32  numControlBytes;
    UInt32  numAlignPad;
    UInt8   handle;

    ASSEST_Value(_this, NULL);
    ASSEST_Value(region, NULL);
    INIT_CLASS(DinMem);

    /* largest P with ceil(P/8) + pad + P*16 <= regionLength. The `pad` (0 or 1)
       aligns pageBuffer to an EVEN address so every returned user pointer is even
       (header is 6 bytes; pages are 16) -- the invariant DinMem_Owner relies on. */
    numMaxPages = regionLength / (UInt32)DINMEM_PAGE_LEN;
    if (numMaxPages > 0xFFFEUL)
    {
        numMaxPages = 0xFFFEUL;
    }
    while (numMaxPages > 0U)
    {
        numControlBytes = (numMaxPages + (UInt32)DINMEM_BITS_PER_BYTE - 1U)
                        / (UInt32)DINMEM_BITS_PER_BYTE;
        numAlignPad = (((WordPtr)region + numControlBytes) & 1U);
        if ((numControlBytes + numAlignPad + numMaxPages * (UInt32)DINMEM_PAGE_LEN)
                <= regionLength)
        {
            break;
        }
        numMaxPages--;
    }

    /* claim a registry slot (1..15) */
    handle = 0U;
    if (numMaxPages > 0U)
    {
        UInt8 indexSlot;

        for (indexSlot = 1U; indexSlot < DINMEM_MAX_HANDLES; indexSlot++)
        {
            if (gDinRegistry[indexSlot] == NULL)
            {
                gDinRegistry[indexSlot] = _this;
                handle = indexSlot;
                break;
            }
        }
    }

    if ((numMaxPages == 0U) || (handle == 0U))
    {
        ExecManagerClass_Destroy(&_this->base);
        return(NULL);
    }

    numControlBytes = (numMaxPages + (UInt32)DINMEM_BITS_PER_BYTE - 1U)
                    / (UInt32)DINMEM_BITS_PER_BYTE;
    numAlignPad = (((WordPtr)region + numControlBytes) & 1U);

    bytes = (UInt8 *)region;
    _this->pageControl  = bytes;
    _this->pageBuffer   = &bytes[numControlBytes + numAlignPad];   /* even address */
    _this->numPages     = (UInt16)numMaxPages;
    _this->numFreePages = (UInt16)numMaxPages;
    _this->numCtrlBytes = (UInt16)numControlBytes;
    _this->lenPage      = DINMEM_PAGE_LEN;
    _this->indexFirstFree = 0U;   /* everything free -> first free page is 0 */
    _this->dinHandle    = handle;

    /* all pages free (extra bits beyond P are never scanned -- loops are
       bounded by numPages) */
    Setmem(_this->pageControl, numControlBytes, 0xFFU);

    DinMem_Prepare(_this);
    DinMem_Run(_this);

    return(_this);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(DinMem, Prepare)
{
    ASSEST_Lifecycle_Void(_this);
    ExecManagerClass_Prepare(&_this->base);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(DinMem, Run)
{
    ASSEST_Lifecycle_Void(_this);
    ExecManagerClass_Run(&_this->base);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(DinMem, Destroy)
{
    ASSEST_Lifecycle_Void(_this);

    if ((_this->dinHandle != 0U) && (_this->dinHandle < DINMEM_MAX_HANDLES))
    {
        gDinRegistry[_this->dinHandle] = NULL;
    }
    ExecManagerClass_Destroy(&_this->base);
}

/*===========================================================================
 * Owner recovery (free function -- no _this).
 *=========================================================================*/

//------------------------------------------------------------------------------
DinMemClass * DinMem_Owner(void * ptr, THeaderAllocStruct * headerOut)
{
    DinMemClass * owner;
    THeaderAllocStruct  header;
    UInt8 *       headerAddr;
    UInt8         handle;
    UInt32        startByte;
    UInt32        runBytes;

    /* A valid user pointer is ALWAYS even: the data region (pageBuffer) is
       even-aligned in Create and the header is 6 bytes (even), so
       user = pageBuffer + startPage*16 + 6 is even. An odd pointer therefore
       cannot be one of ours -- reject it cheaply before touching header memory. */
    if ((ptr == NULL) || (((WordPtr)ptr & 1U) != 0U))
    {
        return(NULL);
    }

    headerAddr = (UInt8 *)ptr - DINMEM_HEADER_SIZE;
    Memcpy(&header, headerAddr, DINMEM_HEADER_SIZE);

    if ((UInt8)(header.pageType & DINMEM_ORIGIN_MASK) != DINMEM_ORIGIN_ALLOC)
    {
        return(NULL);
    }
    if (header.overRun != DINMEM_OVERRUN)
    {
        return(NULL);
    }

    handle = (UInt8)(header.pageType & DINMEM_HANDLE_MASK);
    if ((handle == 0U) || (handle >= DINMEM_MAX_HANDLES))
    {
        return(NULL);
    }
    owner = gDinRegistry[handle];
    if (owner == NULL)
    {
        return(NULL);
    }

    /* geometry must be consistent with the owner */
    if ((header.numPages == 0U) ||
        (((UInt32)header.startPage + (UInt32)header.numPages) > (UInt32)owner->numPages))
    {
        return(NULL);
    }

    startByte = (UInt32)header.startPage * (UInt32)DINMEM_PAGE_LEN;
    runBytes  = (UInt32)header.numPages  * (UInt32)DINMEM_PAGE_LEN;

    /* ptr must be exactly the payload start of that page run */
    if ((UInt8 *)ptr != &owner->pageBuffer[startByte + DINMEM_HEADER_SIZE])
    {
        return(NULL);
    }
    /* trailing canary intact */
    if (owner->pageBuffer[startByte + runBytes - 1U] != DINMEM_OVERRUN)
    {
        return(NULL);
    }

    if (headerOut != NULL)
    {
        *headerOut = header;
    }
    return(owner);
}

/*===========================================================================
 * Allocation core.
 *=========================================================================*/

//------------------------------------------------------------------------------
METHOD(void *, DinMem, Alloc, UInt32 length)
{
    UInt32       needBytes;
    UInt16       wantPages;
    UInt16       runStart;
    UInt16       runLen;
    UInt16       firstFree;
    UInt16       index;
    UInt8 *      base;
    UInt8 *      user;
    THeaderAllocStruct header;

    ASSEST_Ret(_this, NULL);

    if (length == 0U)
    {
        length = 1U;
    }

    /* header + payload + at least one canary byte, rounded up to whole pages */
    needBytes = (UInt32)DINMEM_HEADER_SIZE + length + 1U;
    wantPages = (UInt16)((needBytes + (UInt32)DINMEM_PAGE_LEN - 1U)
                       / (UInt32)DINMEM_PAGE_LEN);
    if ((wantPages == 0U) || (wantPages > _this->numPages))
    {
        return(NULL);
    }

    /* first-fit from the first-free-page hint: all pages below indexFirstFree
       are allocated, so the scan skips that prefix. firstFree records the lowest
       free page actually seen, to update the hint after the run is taken. */
    runStart  = 0U;
    runLen    = 0U;
    firstFree = _this->numPages;   /* sentinel: no free page seen yet */
    for (index = _this->indexFirstFree; index < _this->numPages; index++)
    {
        if (DinBitIsFree(_this->pageControl, index) != 0U)
        {
            if (firstFree == _this->numPages)
            {
                firstFree = index;
            }
            if (runLen == 0U)
            {
                runStart = index;
            }
            runLen++;
            if (runLen == wantPages)
            {
                break;
            }
        }
        else
        {
            runLen = 0U;
        }
    }

    if (runLen != wantPages)
    {
        return(NULL);
    }

    /* reserve the run */
    for (index = 0U; index < wantPages; index++)
    {
        DinBitSetUsed(_this->pageControl, (UInt16)(runStart + index));
    }
    _this->numFreePages = (UInt16)(_this->numFreePages - wantPages);

    /* advance the hint: if the run consumed the lowest free page, the new lower
       bound is just past it; otherwise a smaller (too-short) free gap remains at
       firstFree, which is now the lowest free page. */
    if (firstFree == runStart)
    {
        _this->indexFirstFree = (UInt16)(runStart + wantPages);
    }
    else
    {
        _this->indexFirstFree = firstFree;
    }

    base = &_this->pageBuffer[(UInt32)runStart * (UInt32)DINMEM_PAGE_LEN];
    user = &base[DINMEM_HEADER_SIZE];

    /* write header */
    header.startPage = runStart;
    header.numPages  = wantPages;
    header.pageType  = (UInt8)(DINMEM_ORIGIN_ALLOC | _this->dinHandle);
    header.overRun   = DINMEM_OVERRUN;
    Memcpy(base, &header, DINMEM_HEADER_SIZE);

    /* fill payload tail up to end-of-run with the overrun canary (guarantees
       the last byte of the run carries it) */
    Setmem(&user[length],
           (UInt32)wantPages * (UInt32)DINMEM_PAGE_LEN
               - (UInt32)DINMEM_HEADER_SIZE - length,
           DINMEM_OVERRUN);

    return(user);
}

//------------------------------------------------------------------------------
METHOD(void *, DinMem, Realloc, void * ptr, UInt32 newLength)
{
    DinMemClass * owner;
    THeaderAllocStruct  header;
    UInt32        capacity;
    UInt32        copyLen;
    void *        fresh;

    ASSEST_Ret(_this, NULL);

    if (ptr == NULL)
    {
        return(DinMem_Alloc(_this, newLength));
    }

    owner = DinMem_Owner(ptr, &header);
    if ((owner == NULL) || (owner != _this))
    {
        return(NULL);
    }

    capacity = (UInt32)header.numPages * (UInt32)DINMEM_PAGE_LEN
             - (UInt32)DINMEM_HEADER_SIZE - 1U;
    if (newLength <= capacity)
    {
        return(ptr);   /* fits in place */
    }

    fresh = DinMem_Alloc(_this, newLength);
    if (fresh == NULL)
    {
        return(NULL);  /* old block preserved */
    }

    copyLen = capacity;
    if (copyLen > newLength)
    {
        copyLen = newLength;
    }
    Memcpy(fresh, ptr, copyLen);
    DinMem_Free(_this, ptr);

    return(fresh);
}

//------------------------------------------------------------------------------
METHOD(UInt8, DinMem, Free, void * ptr)
{
    DinMemClass * owner;
    THeaderAllocStruct  header;
    UInt16        index;

    ASSEST_Ret(_this, false);

    owner = DinMem_Owner(ptr, &header);
    if ((owner == NULL) || (owner != _this))
    {
        return(false);
    }

    for (index = 0U; index < header.numPages; index++)
    {
        DinBitSetFree(_this->pageControl, (UInt16)(header.startPage + index));
    }
    _this->numFreePages = (UInt16)(_this->numFreePages + header.numPages);

    /* retreat the first-free-page hint if this block freed a lower page */
    if (header.startPage < _this->indexFirstFree)
    {
        _this->indexFirstFree = header.startPage;
    }

    /* invalidate the header so a use-after-free / double-free is rejected */
    Setmem((UInt8 *)ptr - DINMEM_HEADER_SIZE, DINMEM_HEADER_SIZE, 0U);

    return(true);
}

//------------------------------------------------------------------------------
METHOD_VOID(DinMem, MemoryInfo, UInt32 * total, UInt32 * used, UInt32 * freeBytes)
{
    UInt32 totalBytes;
    UInt32 freeB;

    ASSEST_Void(_this);

    totalBytes = (UInt32)_this->numPages     * (UInt32)DINMEM_PAGE_LEN;
    freeB      = (UInt32)_this->numFreePages * (UInt32)DINMEM_PAGE_LEN;

    if (total != NULL)
    {
        *total = totalBytes;
    }
    if (used != NULL)
    {
        *used = totalBytes - freeB;
    }
    if (freeBytes != NULL)
    {
        *freeBytes = freeB;
    }
}

/*===========================================================================
 * TBlockAllocStruct growable-buffer layer (VND builder API, OOPCpure form) -- layered
 * on the corrected core, so it inherits the R1..R7 fixes. Capacity of a data
 * buffer = numPages*16 - HEADER - 1 (payload the block can hold).
 *=========================================================================*/

//------------------------------------------------------------------------------
/* INTERNAL METHOD (Section 6.3.2): `static` keeps the symbol inside this
   translation unit; `_this` keeps the instance. The guard here is written by
   hand and is STRICTER than the macro would be -- it also proves the block
   belongs to THIS manager, which is the precondition the caller cannot
   express (Section 7.1.1). */
/** @brief Payload capacity, in bytes, of a data buffer owned by this manager.
 *  @retval 0  data is NULL, or the block is not owned by this manager. */
static DECLARE_METHOD(UInt32, DinMem, BlockCapacity, void * data)

//------------------------------------------------------------------------------
static METHOD(UInt32, DinMem, BlockCapacity, void * data)
{
    THeaderAllocStruct header;

    ASSEST_Ret(_this, 0U);

    /* Second condition, stricter than the guard: the block must belong to
       THIS manager. It is the precondition the caller cannot express
       (Section 7.1.1), which is why it lives here and not in the caller. */
    if ((data == NULL) || (DinMem_Owner(data, &header) != _this))
    {
        return(0U);
    }
    return((UInt32)header.numPages * (UInt32)DINMEM_PAGE_LEN
           - (UInt32)DINMEM_HEADER_SIZE - 1U);
}

//------------------------------------------------------------------------------
METHOD(TBlockAllocStruct *, DinMem, BlockAlloc, TBlockAllocStruct * blockAlloc, UInt32 length)
{
    UInt8  blockIsOwned;
    UInt32 capacity;
    void * fresh;

    ASSEST_Ret(_this, NULL);

    if (length == 0U)
    {
        length = 8U;
    }

    blockIsOwned = false;
    if (blockAlloc == NULL)
    {
        /* allocate the TBlockAllocStruct struct itself from this manager */
        blockAlloc = (TBlockAllocStruct *)DinMem_Alloc(_this, (UInt32)sizeof(TBlockAllocStruct));
        if (blockAlloc == NULL)
        {
            return(NULL);
        }
        Setmem(blockAlloc, (UInt32)sizeof(TBlockAllocStruct), 0U);
        blockAlloc->control = MEMORY_ALLOC;   /* block struct is a managed alloc */
        blockIsOwned = true;
    }

    /* validate an existing data buffer belongs to this manager */
    if ((blockAlloc->data != NULL) && (DinMem_BlockCapacity(_this, blockAlloc->data) == 0U)
        && (DinMem_Owner(blockAlloc->data, NULL) != _this))
    {
        if (blockIsOwned != false)
        {
            (void)DinMem_Free(_this, blockAlloc);
        }
        return(NULL);
    }

    capacity = DinMem_BlockCapacity(_this, blockAlloc->data);
    if (capacity < length)
    {
        fresh = DinMem_Realloc(_this, blockAlloc->data, length);
        if (fresh == NULL)
        {
            if (blockIsOwned != false)
            {
                (void)DinMem_Free(_this, blockAlloc);
            }
            return(NULL);
        }
        blockAlloc->data = fresh;
    }
    return(blockAlloc);
}

//------------------------------------------------------------------------------
METHOD(TBlockAllocStruct *, DinMem, DataAlloc, TBlockAllocStruct ** blockAlloc, void * data, UInt32 length)
{
    UInt32        totalLength;
    TBlockAllocStruct * block;

    ASSEST_Ret(_this, NULL);

    totalLength = length;
    block = NULL;
    if ((blockAlloc != NULL) && (*blockAlloc != NULL))
    {
        totalLength += (UInt32)(*blockAlloc)->dataLength;
        block = *blockAlloc;
    }

    block = DinMem_BlockAlloc(_this, block, totalLength);
    if (block == NULL)
    {
        return(NULL);
    }

    if (DinMem_AddData(block, data, length) == NULL)
    {
        if ((blockAlloc == NULL) || (*blockAlloc == NULL))
        {
            (void)DinMem_FreeBlock(block);
            return(NULL);
        }
    }
    if (blockAlloc != NULL)
    {
        *blockAlloc = block;
    }
    return(block);
}

//------------------------------------------------------------------------------
void * DinMem_AddData(TBlockAllocStruct * blockAlloc, void * value, UInt32 length)
{
    DinMemClass * owner;
    THeaderAllocStruct  header;
    UInt32        capacity;
    UInt32        insertPos;
    void *        dataReturn;

    if ((blockAlloc == NULL) || (value == NULL) || (length == 0U))
    {
        return(NULL);
    }

    insertPos = (UInt32)blockAlloc->dataLength;

    owner    = NULL;
    capacity = 0U;
    if (blockAlloc->data != NULL)
    {
        owner = DinMem_Owner(blockAlloc->data, &header);
        if (owner == NULL)
        {
            return(NULL);
        }
        capacity = (UInt32)header.numPages * (UInt32)DINMEM_PAGE_LEN
                 - (UInt32)DINMEM_HEADER_SIZE - 1U;
    }

    dataReturn = blockAlloc->data;
    if (capacity < (insertPos + length))
    {
        if (owner == NULL)
        {
            return(NULL);            /* no buffer + no manager to grow it */
        }
        dataReturn = DinMem_Realloc(owner, blockAlloc->data, insertPos + length);
        if (dataReturn == NULL)
        {
            return(NULL);
        }
        blockAlloc->data = dataReturn;
    }

    Memcpy((UInt8 *)dataReturn + insertPos, value, length);
    blockAlloc->dataLength = (UInt16)(insertPos + length);
    return(dataReturn);
}

//------------------------------------------------------------------------------
void DinMem_SetData(TBlockAllocStruct * blockAlloc, void * value, UInt32 length)
{
    if ((blockAlloc == NULL) || (value == NULL) || (length == 0U))
    {
        return;
    }
    blockAlloc->dataLength = 0U;
    (void)DinMem_AddData(blockAlloc, value, length);
}

//------------------------------------------------------------------------------
UInt8 DinMem_FreeBlock(TBlockAllocStruct * blockAlloc)
{
    DinMemClass * owner;

    if (blockAlloc == NULL)
    {
        return(false);
    }

    if (blockAlloc->data != NULL)
    {
        owner = DinMem_Owner(blockAlloc->data, NULL);
        if ((owner == NULL) || (DinMem_Free(owner, blockAlloc->data) != true))
        {
            return(false);
        }
        blockAlloc->data = NULL;
    }

    if ((UInt8)(blockAlloc->control & MEMORY_CONTROL) == MEMORY_ALLOC)
    {
        /* the block struct itself is a managed allocation -> free it */
        owner = DinMem_Owner(blockAlloc, NULL);
        if (owner == NULL)
        {
            return(false);
        }
        return(DinMem_Free(owner, blockAlloc));
    }

    /* caller-owned block struct: just clear it */
    Setmem(blockAlloc, (UInt32)sizeof(TBlockAllocStruct), 0U);
    return(true);
}

__EXTERN_C_END
