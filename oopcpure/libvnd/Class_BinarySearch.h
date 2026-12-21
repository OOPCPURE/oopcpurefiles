//------------------------------------------------------------------------------
/**
 * @file    Class_BinarySearch.h
 * @brief   BinarySearchClass -- generic logarithmic (O(log n)) search over an
 *          ordered record table, using a caller-supplied key-compare callback.
 * @author  Celso de Oliveira
 * @version 1
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 *
 * @par Origin / Authorship
 * OOPCpure conversion of the VNDBS BinarySearch (Celso de Oliveira, M.Sc.
 * dissertation, UFMG, 2012). The 2012 lifecycle base (TExecManagerStruct) is superseded
 * by the OOPCpure root ExecManagerClass; the original sources are kept under
 * @c consolidate/VNDBS/_origin2012/ (repo-relative) as prior art. The
 * divide-and-conquer search body is preserved.
 */
#ifndef Class_BinarySearchH
#define Class_BinarySearchH

#include "RFC_OOP_C.h"
__EXTERN_C

/* RULE 16: _VERSION and _HISTORY_DEPTH MUST be defined before DECLARE_CLASS. */
#define BinarySearchClass_VERSION        1
#define BinarySearchClass_HISTORY_DEPTH  4
#define BinarySearchClass_STACK_MAX 104     /**< worst-method stack, in bytes */

struct BinarySearchClass;

//------------------------------------------------------------------------------
/**
 * @brief  Key comparison callback (signed 3-way result).
 * @param[in] binarySearch  Owning instance (gives access to keyValue/dataTable).
 * @param[in] indexTarget   Record index to compare against the search key.
 * @return 0 if equal, >0 if the record key is greater, <0 if smaller.
 * @note   Return type is @c Int8 (signed): the search relies on the <0 branch to
 *         distinguish "smaller" -- a @c UInt8 return would make it unreachable.
 */
typedef Int8 (*BinarySearchCompareKeyFunction)(
    struct BinarySearchClass * binarySearch, UInt32 indexTarget);

//------------------------------------------------------------------------------
/**
 * @class BinarySearchClass
 * @brief Ordered-table binary search descriptor (composes ExecManagerClass).
 */
/* OOPCPURE-CLASSIFY: CLASS -- STEP 2 state-as-first-parameter: the 2012
   VNDBS original took TBinarySearch * as the first argument of the search
   and of Create/Update/Copy/Destroy. State object: the table geometry (key
   size, key offset, record stride, record count), the table base and the
   compare callback, retained between searches. File:
   Class_BinarySearch.{c,h}. */
/* OOPCPURE-REMEDIATE: No D1..D15 entry matches verbatim -- reviewed
   2026-08-16 -- but one defect outside the catalog was fixed and is
   recorded here: the 2012 compare callback returned UInt8 for a THREE-WAY
   result, so "less than" could not be expressed and wrapped to a large
   positive value; the callback is now signed (Int8) and the search reads it
   as a signed three-way comparison. D1 is the nearest entry and it is the
   mirror image of this one -- a domain that was unsigned where it had to be
   signed. */
/* OOPCPURE-VERIFY: KAT-PASSED -- test/build_test.bat 5529 passed 0 failed, secao SortSearch (MSVC, 2026-08-14) */
DECLARE_CLASS(BinarySearch)
    //--------------------------------------------------------------------------
    UInt16                          keySize;      /**< key width in bytes.        */
    UInt16                          keyOffset;    /**< key offset inside a record.*/
    UInt16                          regSize;      /**< record (stride) size.      */
    UInt16                          regOccurr;    /**< number of records.         */
    void *                          dataTable;    /**< base of the ordered table. */
    void *                          keyValue;     /**< current search key.        */
    BinarySearchCompareKeyFunction  compareKeyFunction;
END_CLASS(BinarySearch)

//------------------------------------------------------------------------------
/**
 * @brief  Initialize a binary-search instance.
 * @param[in,out] _this      Instance pointer (storage supplied by the caller).
 * @param[in] keySize        Key width in bytes.
 * @param[in] keyOffset      Key offset inside a record.
 * @param[in] regSize        Record stride in bytes.
 * @param[in] regOccurr      Number of records in the table.
 * @param[in] dataTable      Base pointer of the ordered table.
 * @param[in] compareKeyFunction  Key comparison callback (MUST be non-NULL).
 * @return Initialized instance, or NULL if @p _this is NULL.
 * @retval NULL  _this was NULL -- the ASSEST_Value guard rejected it.
 */
DECLARE_METHOD_CREATE(BinarySearch,
    UInt16 keySize, UInt16 keyOffset, UInt16 regSize, UInt16 regOccurr,
    void * dataTable, BinarySearchCompareKeyFunction compareKeyFunction)

//------------------------------------------------------------------------------
/** @brief Re-arm the descriptor with a new table/callback (clears prior state). */
DECLARE_METHOD_VOID(BinarySearch, Update,
    UInt16 keySize, UInt16 keyOffset, UInt16 regSize, UInt16 regOccurr,
    void * dataTable, BinarySearchCompareKeyFunction compareKeyFunction)

//------------------------------------------------------------------------------
/** @brief Copy the search descriptor fields from @p source into @p _this. */
DECLARE_METHOD_VOID(BinarySearch, Copy, struct BinarySearchClass * source)

//------------------------------------------------------------------------------
/**
 * @brief  Binary search for @p keyValue in the ordered table.
 * @param[in,out] _this      Instance pointer.
 * @param[out]    keyMiddle  Receives the matched index (or insertion point).
 * @param[in]     keyValue   Search key (stored for the compare callback).
 * @return 1 (true) if found; 0 (false) if not found; @retval -1 invalid object.
 */
DECLARE_METHOD(Int32, BinarySearch, Search, Int32 * keyMiddle, void * keyValue)

//------------------------------------------------------------------------------
/** @brief Lifecycle: -> CLASS_PREPARED. */
DECLARE_METHOD_VOID_LIFECYCLE(BinarySearch, Prepare)

//------------------------------------------------------------------------------
/** @brief Lifecycle: -> CLASS_RUNNING. */
DECLARE_METHOD_VOID_LIFECYCLE(BinarySearch, Run)

//------------------------------------------------------------------------------
/** @brief Terminal: zero the base and free the instance if heap-allocated. */
DECLARE_METHOD_VOID_LIFECYCLE(BinarySearch, Destroy)

__EXTERN_C_END

#endif /* Class_BinarySearchH */
