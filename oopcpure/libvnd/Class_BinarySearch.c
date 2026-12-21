//------------------------------------------------------------------------------
/**
 * @file    Class_BinarySearch.c
 * @brief   BinarySearchClass implementation (OOPCpure conversion of the VNDBS
 *          BinarySearch, 2012). Divide-and-conquer search body preserved.
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 */
#include "Class_BinarySearch.h"

__EXTERN_C

CREATE_CLASS(BinarySearch)

//------------------------------------------------------------------------------
METHOD_CREATE(BinarySearch,
    UInt16 keySize, UInt16 keyOffset, UInt16 regSize, UInt16 regOccurr,
    void * dataTable, BinarySearchCompareKeyFunction compareKeyFunction)
{
    ASSEST_Value(_this, NULL);
    INIT_CLASS(BinarySearch);

    _this->keySize            = keySize;
    _this->keyOffset          = keyOffset;
    _this->regSize            = regSize;
    _this->regOccurr          = regOccurr;
    _this->dataTable          = dataTable;
    _this->keyValue           = NULL;
    _this->compareKeyFunction = compareKeyFunction;

    BinarySearch_Prepare(_this);
    BinarySearch_Run(_this);
    return(_this);
}

//------------------------------------------------------------------------------
METHOD_VOID(BinarySearch, Update,
    UInt16 keySize, UInt16 keyOffset, UInt16 regSize, UInt16 regOccurr,
    void * dataTable, BinarySearchCompareKeyFunction compareKeyFunction)
{
    ASSEST_Void(_this);

    _this->keySize            = keySize;
    _this->keyOffset          = keyOffset;
    _this->regSize            = regSize;
    _this->regOccurr          = regOccurr;
    _this->dataTable          = dataTable;
    _this->keyValue           = NULL;
    _this->compareKeyFunction = compareKeyFunction;
}

//------------------------------------------------------------------------------
METHOD_VOID(BinarySearch, Copy, struct BinarySearchClass * source)
{
    ASSEST_Void(_this);
    ASSEST_ArgPtrVoid(source);

    _this->keySize            = source->keySize;
    _this->keyOffset          = source->keyOffset;
    _this->regSize            = source->regSize;
    _this->regOccurr          = source->regOccurr;
    _this->dataTable          = source->dataTable;
    _this->keyValue           = source->keyValue;
    _this->compareKeyFunction = source->compareKeyFunction;
}

//------------------------------------------------------------------------------
METHOD(Int32, BinarySearch, Search, Int32 * keyMiddle, void * keyValue)
{
    Int32   keyLeft;
    Int32   keyRight;
    Int32   retValue;
    Int32   lastRetValue;
    Int32   auxKey;

    ASSEST_Ret(_this, -1);
    ASSEST_Arg(keyMiddle != NULL, -1);

    keyRight        = (Int32)_this->regOccurr;
    _this->keyValue = keyValue;

    *(keyMiddle) = keyLeft = 0;

    if ((retValue = _this->compareKeyFunction(_this, 0)) == 0)
    {
        return(true);
    }
    if (retValue > 0)
    {
        return(false);
    }
    if ((retValue = _this->compareKeyFunction(_this, keyRight - 1)) == 0)
    {
        *(keyMiddle) = (keyRight - 1);
        return(true);
    }
    if (retValue < 0)
    {
        *(keyMiddle) = keyRight;
        return(false);
    }
    lastRetValue = _this->compareKeyFunction(_this, *keyMiddle);
    do
    {
        auxKey        = *(keyMiddle) = (keyRight + keyLeft);
        *(keyMiddle) /= 2;

        if ((retValue = _this->compareKeyFunction(_this, *keyMiddle)) > 0)
        {
            if (!*(keyMiddle))
            {
                return(false);
            }
            if (keyLeft == (*(keyMiddle) - 1))
            {
                if ((retValue = _this->compareKeyFunction(_this, keyLeft)) == 0)
                {
                    *(keyMiddle) = keyLeft;
                    return(true);
                }
                else if (retValue < 0)
                {
                    return(false);
                }
                if (!keyLeft)
                {
                    *(keyMiddle) = keyLeft;
                    return(false);
                }
                *(keyMiddle) = keyLeft;
                return(false);
            }
            if ((auxKey % 2))
            {
                if (*(keyMiddle) < keyLeft)
                {
                    ++*(keyMiddle);
                }
            }
            keyRight = *(keyMiddle);
        }
        else
        {
            if (retValue < 0)
            {
                if (!keyRight)
                {
                    ++*(keyMiddle);
                    return(false);
                }
                if (keyRight == (*(keyMiddle) + 1))
                {
                    if ((retValue = _this->compareKeyFunction(_this, keyRight)) == 0)
                    {
                        *(keyMiddle) = keyRight;
                        return(true);
                    }
                    else if (retValue < 0)
                    {
                        *(keyMiddle) = keyRight + 1;
                        return(false);
                    }
                    *(keyMiddle) = keyRight;
                    return(false);
                }
                keyLeft = *(keyMiddle);
            }
            else
            {
                return(true);
            }
        }
        lastRetValue = retValue;
    } while (keyRight > keyLeft);

    *(keyMiddle) += (retValue > 0);

    return(false);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(BinarySearch, Prepare)
{
    ASSEST_Lifecycle_Void(_this);
    ExecManagerClass_Prepare(&_this->base);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(BinarySearch, Run)
{
    ASSEST_Lifecycle_Void(_this);
    ExecManagerClass_Run(&_this->base);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(BinarySearch, Destroy)
{
    ASSEST_Lifecycle_Void(_this);
    ExecManagerClass_Destroy(&_this->base);
}

__EXTERN_C_END
