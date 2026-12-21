//------------------------------------------------------------------------------
/**
 * @file    Class_QuickSort.c
 * @brief   QuickSortClass implementation (OOPCpure conversion of the VNDBS
 *          QuickSort, 2012). Hoare partition + sort-and-verify retry preserved.
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 */
#include "Class_QuickSort.h"
#include "Memcpy.h"    /* LibVnd primitive: no libc <string.h> memcpy in projects/ */
//#include <stdio.h>
__EXTERN_C

CREATE_CLASS(QuickSort)

//------------------------------------------------------------------------------
/**
 * @brief  Recursive Hoare partition over [keyLeft, keyHigh] of the record table.
 * @note   Internal helper (not a public method); pivot scratch is @p ptrMiddle.
 * @note   Indices are SIGNED (Int32): a Hoare partition legitimately drives
 *         @c indexRight one step below @c keyLeft (to @c -1 when @c keyLeft is 0)
 *         after the final in-place swap. On signed indices that value fails the
 *         @c indexLeft<=indexRight test and the loop/recursion terminate cleanly;
 *         the unsigned form the 2012 source carried wraps @c -1 to @c 0xFFFFFFFF,
 *         which re-enters the loop and dereferences a wild record pointer (fixed).
 */
static void QuickSort_ProcessDataTable(
    QuickSortClass * _this, Int32 keyLeft, Int32 keyHigh )
{
    Int32    indexLeft;
	Int32    indexMiddle;
    Int32    indexRight;
    
    indexLeft  = keyLeft;
    indexRight = keyHigh;
    indexMiddle = _this->dataTable[((keyLeft + keyHigh) / 2)];
    if (_this->debugFunction)
    {
        _this->debugFunction(_this, indexLeft, indexRight);
    }else
    {
        ++_this->callCount;
    }

    do
    {
        while ((indexLeft < keyHigh) && (_this->compareKeyFunction(_this, (void*)_this->dataTable[indexLeft], (void*)indexMiddle) < 0) )
        {
           ++indexLeft;
        }
        while ((indexRight > keyLeft) && (_this->compareKeyFunction(_this, (void*)_this->dataTable[indexRight], (void*)indexMiddle) > 0) )
        {
            --indexRight;
        }

        if (indexRight && (indexLeft <= indexRight))
        {
            _this->swapElementFunction(_this, (void*)indexLeft, (void*)indexRight);
            ++indexLeft;
            --indexRight;
            if (indexLeft > indexRight)
            {
                break;
            }
        }
    } while (indexLeft <= indexRight && indexRight);

    if (keyLeft < indexRight)
    {
        QuickSort_ProcessDataTable(_this, keyLeft, indexRight );
    }
    if (indexLeft < keyHigh)
    {
        QuickSort_ProcessDataTable(_this, indexLeft, keyHigh );
    }
    --_this->callCount;
}

//------------------------------------------------------------------------------
/**
 * @brief  Recursive Hoare partition over [keyLeft, keyHigh] of the record table.
 * @note   Internal helper (not a public method); pivot scratch is @p ptrMiddle.
 * @note   Indices are SIGNED (Int32): a Hoare partition legitimately drives
 *         @c indexRight one step below @c keyLeft (to @c -1 when @c keyLeft is 0)
 *         after the final in-place swap. On signed indices that value fails the
 *         @c indexLeft<=indexRight test and the loop/recursion terminate cleanly;
 *         the unsigned form the 2012 source carried wraps @c -1 to @c 0xFFFFFFFF,
 *         which re-enters the loop and dereferences a wild record pointer (fixed).
 */
static void QuickSort_ProcessDataValues(
    QuickSortClass * _this, Int32 keyLeft, Int32 keyHigh, UInt8 * ptrMiddle)
{
    Int32    indexLeft;
    Int32    indexRight;
    UInt8 *  ptrLeft;
    UInt8 *  ptrRight;
    char      bufferDebug[512];

    indexLeft  = keyLeft;
    indexRight = keyHigh;
    Memcpy(ptrMiddle,
           ((UInt8 *)_this->dataValues) + (((keyLeft + keyHigh) / 2) * _this->regSize),
           _this->regSize);
    if (_this->debugFunction)
    {
        _this->debugFunction(_this, indexLeft , indexRight );
    }else
    {
        ++_this->callCount;
    }
    do
    {
        ptrLeft  = ((UInt8 *)_this->dataValues) + (indexLeft  * _this->regSize);
        ptrRight = ((UInt8 *)_this->dataValues) + (indexRight * _this->regSize);

        while ((_this->compareKeyFunction(_this, ptrLeft, ptrMiddle) < 0) &&
               (indexLeft < keyHigh))
        {
            indexLeft++;
            ptrLeft += _this->regSize;
        }
        while ((_this->compareKeyFunction(_this, ptrRight, ptrMiddle) > 0) &&
               (indexRight > keyLeft))
        {
            indexRight--;
            ptrRight -= _this->regSize;
        }

        if (indexLeft <= indexRight)
        {
            _this->swapElementFunction(_this, ptrLeft, ptrRight);
            ++indexLeft;
            --indexRight;
            if (indexLeft <= indexRight)
            {
                ptrLeft  += _this->regSize;
                ptrRight -= _this->regSize;
            }else
            {
                break;
            }
        }
    } while (indexLeft <= indexRight);

    if (keyLeft < indexRight)
    {
        QuickSort_ProcessDataValues(_this, keyLeft, indexRight, ptrMiddle);
    }
    if (indexLeft < keyHigh)
    {
        QuickSort_ProcessDataValues(_this, indexLeft, keyHigh, ptrMiddle);
    }
}

//------------------------------------------------------------------------------
METHOD_CREATE(QuickSort,
    UInt16 keySize, UInt16 keyOffset, UInt16 regSize, UInt32 regOccurr,
    UInt32 * dataTable, void * dataValues, QuickSortCompareKeyFunction compareKeyFunction,
    QuickSortSwapElementFunction swapElementFunction)
{
    ASSEST_Value(_this, NULL);
	Setmem(_this, sizeof(QuickSortClass),0);
    INIT_CLASS(QuickSort);

    _this->keySize             = keySize;
    _this->keyOffset           = keyOffset;
    _this->regSize             = regSize;
    _this->regOccurr           = regOccurr;
    _this->dataTable           = dataTable;
    _this->dataValues          = dataValues;
    _this->compareKeyFunction  = compareKeyFunction;
    _this->swapElementFunction = swapElementFunction;

    QuickSort_Prepare(_this);
    QuickSort_Run(_this);
    return(_this);
}

//------------------------------------------------------------------------------
METHOD_VOID(QuickSort, Update,
    UInt16 keySize, UInt16 keyOffset, UInt16 regSize, UInt32 regOccurr,
    UInt32 * dataTable, void * dataValues, QuickSortCompareKeyFunction compareKeyFunction,
    QuickSortSwapElementFunction swapElementFunction)
{
    ASSEST_Void(_this);
    Setmem(_this, sizeof(QuickSortClass), 0);

    _this->keySize             = keySize;
    _this->keyOffset           = keyOffset;
    _this->regSize             = regSize;
    _this->regOccurr           = regOccurr;
    _this->dataTable           = dataTable;
    _this->dataValues          = dataValues;
    _this->compareKeyFunction  = compareKeyFunction;
    _this->swapElementFunction = swapElementFunction;
}

//------------------------------------------------------------------------------
METHOD_VOID(QuickSort, Copy, struct QuickSortClass * source)
{
    ASSEST_Void(_this);
    ASSEST_ArgPtrVoid(source);
    Setmem(_this, sizeof(QuickSortClass), 0);       

    _this->keySize             = source->keySize;
    _this->keyOffset           = source->keyOffset;
    _this->regSize             = source->regSize;
    _this->regOccurr           = source->regOccurr;
    _this->dataTable           = source->dataTable;
    _this->dataValues          = source->dataValues;
    _this->compareKeyFunction  = source->compareKeyFunction;
    _this->swapElementFunction = source->swapElementFunction;
}

//------------------------------------------------------------------------------
METHOD(Int8, QuickSort, Sort)
{
    bool     status;
    UInt32   indexRecord;
    UInt32   tries;
    UInt8 *  dataValues;
    UInt8 *  dataValuesNext;
    UInt8 *  ptrMiddle;

    ASSEST_Ret(_this, 0);

    /* A table of 0 or 1 record is trivially sorted (guards regOccurr-1). */
    if (_this->regOccurr < 2U)
    {
        return(1);
    }

    ptrMiddle = (UInt8 *)MALLOC_CLASS(_this->regSize);
    if (ptrMiddle == NULL)
    {
        return(0);
    }

    tries = QUICKSORT_MAX_TRIES;
    do
    {
        QuickSort_ProcessDataValues(_this, 0, (Int32)(_this->regOccurr - 1U), ptrMiddle);

        status        = true;
        dataValuesNext = dataValues = (UInt8 *)_this->dataValues;
        dataValuesNext += _this->regSize;
        for (indexRecord = 0U; indexRecord < (UInt32)(_this->regOccurr - 1U); indexRecord++)
        {
            if (_this->compareKeyFunction(_this, dataValues, dataValuesNext) > 0)
            {
                status = false;
                break;
            }
            dataValues     += _this->regSize;
            dataValuesNext += _this->regSize;
        }
    } while (!status && --tries);

    FREE_CLASS(ptrMiddle);
    if (!status)
    {
        if (_this->debugFunction)
        {
            _this->debugFunction(_this, -1, -1);
        }
    }
    return((Int8)status);
}

//------------------------------------------------------------------------------
METHOD(Int8, QuickSort, SortDataTable)
{
    bool     status;
    UInt32   indexRecord,indexNextRecord;
    UInt32   tries;

    ASSEST_Ret(_this, 0);

    /* A table of 0 or 1 record is trivially sorted (guards regOccurr-1). */
    if (_this->regOccurr < 2U)
    {
        return(1);
    }

    tries = QUICKSORT_MAX_TRIES;
    do
    {
        QuickSort_ProcessDataTable(_this, 0, (Int32)(_this->regOccurr - 1U) );

        status         = true;
        for (indexRecord = 0U, indexNextRecord = 1; indexRecord < (UInt32)(_this->regOccurr - 1U); indexRecord++,indexNextRecord++)
        {
            if (_this->compareKeyFunction(_this, (void*)_this->dataTable[indexRecord], (void*)_this->dataTable[indexNextRecord]) > 0)
            {
                status = false;
                break;
            }
        }
    } while (!status && --tries);

    if (!status)
    {
        if (_this->debugFunction)
        {
            _this->debugFunction(_this, -1, -1);
        }
    }

    return((Int8)status);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(QuickSort, Prepare)
{
    ASSEST_Lifecycle_Void(_this);
    ExecManagerClass_Prepare(&_this->base);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(QuickSort, Run)
{
    ASSEST_Lifecycle_Void(_this);
    ExecManagerClass_Run(&_this->base);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(QuickSort, Destroy)
{
    ASSEST_Lifecycle_Void(_this);
    ExecManagerClass_Destroy(&_this->base);
}

__EXTERN_C_END
