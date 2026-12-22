//------------------------------------------------------------------------------
/**
 * @file    Class_QuickSort.h
 * @brief   QuickSortClass -- generic in-place quicksort over a record table,
 *          driven by caller-supplied compare and swap callbacks.
 * @author  Celso de Oliveira
 * @version 1
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 *
 * @par Origin / Authorship
 * OOPCpure conversion of the VNDBS QuickSort (Celso de Oliveira, M.Sc.
 * dissertation, UFMG, 2012). The 2012 lifecycle base (TExecManagerStruct) is superseded
 * by the OOPCpure root ExecManagerClass; the original sources are kept under
 * @c consolidate/VNDBS/_origin2012/ (repo-relative) as prior art. The Hoare
 * partition and the sort-and-verify retry (QUICKSORT_MAX_TRIES) are
 * preserved.
 */
#ifndef Class_QuickSortH
#define Class_QuickSortH

#include "RFC_OOP_C.h"
__EXTERN_C

/* RULE 16: _VERSION and _HISTORY_DEPTH MUST be defined before DECLARE_CLASS. */
/* Version 2 (2026-12-06): the 2026-10-02 layout change -- dataTable became the
   UInt32 INDEX table, dataValues (records) was added, regOccurr widened to
   UInt32, callCount/counterProccess/debugFunction added -- left this at 1.
   Rule 14: a layout change MUST bump _VERSION (layout hash 1e7f42ca -> 4893bfb8). */
#define QuickSortClass_VERSION        2
#define QuickSortClass_HISTORY_DEPTH  4
#define QuickSortClass_STACK_MAX 280     /**< worst-method stack, in bytes */

#define QUICKSORT_MAX_TRIES  3

struct QuickSortClass;

//------------------------------------------------------------------------------
/**
 * @brief  Compare two records.
 * @return <0 if @p targetData sorts before @p sourceData, 0 if equal, >0 after.
 */
typedef Int8 (*QuickSortCompareKeyFunction)(
    struct QuickSortClass * quickSort, const void * targetData, const void * sourceData);

//------------------------------------------------------------------------------
/** @brief Swap the two records in place. */
typedef void (*QuickSortSwapElementFunction)(
    struct QuickSortClass * quickSort, const void * targetData, const void * sourceData);

//------------------------------------------------------------------------------
/**
 * @class QuickSortClass
 * @brief Generic quicksort descriptor (composes ExecManagerClass).
 */
/* OOPCPURE-CLASSIFY: CLASS -- STEP 2 state-as-first-parameter: the 2012
   VNDBS original took TQuickSort * as the first argument of every entry
   point. State object: the table geometry (key size, key offset, record
   stride, record count), the table base and the compare/swap callbacks,
   retained across the sort. File: Class_QuickSort.{c,h}. */
/* OOPCPURE-REMEDIATE: NONE -- D1..D15 reviewed 2026-08-16. The Hoare
   partition is preserved from the 2012 source; unlike its BinarySearch
   sibling, the compare callback was already signed (Int8) and the swap
   callback returns void, so the signedness defect that hit the search does
   not exist here. No length domain crosses a wire, no shared counter, no
   timeout. */
/* OOPCPURE-VERIFY: KAT-PASSED -- test/build_test.bat 5529 passed 0 failed, secao SortSearch (MSVC, 2026-08-14) */
DECLARE_CLASS(QuickSort)
    //--------------------------------------------------------------------------
    UInt16                        callCount;      /**< key width in bytes.        */
    UInt32                        counterProccess;
    void                         (*debugFunction)(struct QuickSortClass * _this, UInt32 indexLeft, UInt32 indexRight);
    UInt16                        keySize;      /**< key width in bytes.        */
    UInt16                        keyOffset;    /**< key offset inside a record.*/
    UInt16                        regSize;      /**< record (stride) size.      */
    UInt32                        regOccurr;    /**< number of records.         */
    UInt32 *                      dataTable;    /**< base of the index table.   */
    void *                        dataValues;   /**< base of the data table.    */
    QuickSortCompareKeyFunction   compareKeyFunction;
    QuickSortSwapElementFunction  swapElementFunction;
END_CLASS(QuickSort)

//------------------------------------------------------------------------------
/**
 * @brief  Initialize a quicksort instance.
 * @param[in,out] _this      Instance pointer (storage supplied by the caller).
 * @param[in] keySize        Key width in bytes.
 * @param[in] keyOffset      Key offset inside a record.
 * @param[in] regSize        Record stride in bytes.
 * @param[in] regOccurr      Number of records in the table.
 * @param[in] dataTable      Base pointer to the index of the table to be sorted.
 * @param[in] dataValues     Base pointer to the data values of the table to be sorted.
 * @param[in] compareKeyFunction   Compare callback (MUST be non-NULL).
 * @param[in] swapElementFunction  Swap callback (MUST be non-NULL).
 * @return Initialized instance, or NULL if @p _this is NULL.
 * @retval NULL  _this was NULL -- the ASSEST_Value guard rejected it.
 */
DECLARE_METHOD_CREATE(QuickSort,
    UInt16 keySize, UInt16 keyOffset, UInt16 regSize, UInt32 regOccurr,
    UInt32 * dataTable, void * dataValues,QuickSortCompareKeyFunction compareKeyFunction,
    QuickSortSwapElementFunction swapElementFunction)

//------------------------------------------------------------------------------
/** @brief Re-arm the descriptor with a new table/callbacks. */
DECLARE_METHOD_VOID(QuickSort, Update,
    UInt16 keySize, UInt16 keyOffset, UInt16 regSize, UInt32 regOccurr,
    UInt32 * dataTable,  void * dataValues, QuickSortCompareKeyFunction compareKeyFunction,
    QuickSortSwapElementFunction swapElementFunction)

//------------------------------------------------------------------------------
/** @brief Copy the descriptor fields from @p source into @p _this. */
DECLARE_METHOD_VOID(QuickSort, Copy, struct QuickSortClass * source)

//------------------------------------------------------------------------------
/**
 * @brief  Sort the table in place (Hoare partition + sort-and-verify retry).
 * @param[in,out] _this  Instance pointer.
 * @return 1 (true) if sorted/verified; 0 (false) on failure or invalid object.
 * @retval 0  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(Int8, QuickSort, Sort)

//------------------------------------------------------------------------------
/**
 * @brief  Sort the table in place (Hoare partition + sort-and-verify retry).
 * @param[in,out] _this  Instance pointer.
 * @return 1 (true) if sorted/verified; 0 (false) on failure or invalid object.
 * @retval 0  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(Int8, QuickSort, SortDataTable)

//------------------------------------------------------------------------------
/** @brief Lifecycle: -> CLASS_PREPARED. */
DECLARE_METHOD_VOID_LIFECYCLE(QuickSort, Prepare)

//------------------------------------------------------------------------------
/** @brief Lifecycle: -> CLASS_RUNNING. */
DECLARE_METHOD_VOID_LIFECYCLE(QuickSort, Run)

//------------------------------------------------------------------------------
/** @brief Terminal: zero the base and free the instance if heap-allocated. */
DECLARE_METHOD_VOID_LIFECYCLE(QuickSort, Destroy)

__EXTERN_C_END

#endif /* Class_QuickSortH */
