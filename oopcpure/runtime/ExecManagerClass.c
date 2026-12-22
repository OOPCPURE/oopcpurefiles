//------------------------------------------------------------------------------
/**
 * @file    ExecManagerClass.c
 * @brief   ExecManagerClass implementation -- OOPCpure root class lifecycle.
 * @author  Celso de Oliveira <celso.olvra@oopcpure.com>
 * @date    2026-06-24
 * @version 1
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 *
 * @par Origin
 * Re-implemented to the OOPCpure (draft-01) rich API. The legacy version in
 * Origin/ExecManagerClass.c (appStatus/previusStatus, Begin/Start/Error/Restore)
 * is kept only as historical reference.
 */

/* RULE 17: the first #include MUST be the matching class header. */
#include "ExecManagerClass.h"

//------------------------------------------------------------------------------
/**
 * @note integrity is written BEFORE appStatus (Section 14.6). The allocation
 *       flag (RFC_FLAG_ALLOC_DYNAMIC) is set by RFC_MarkDynamic AFTER this
 *       call (see CALL_CREATE_ALLOC), so zeroing flags here is safe.
 */
void ExecManagerClass_Create(
    ExecManagerClass      * _this,
    const char * const   * className,
    uint16_t               classSize,
    uint8_t                classVersion,
    uint8_t                historyDepth)
{
    if (_this == NULL)
    {
        return;
    }
    /* MISALIGNED instance (Standard 14.8): the alignment of the TYPE is right
     * by construction, so no static check sees the error -- what can be wrong
     * is the ADDRESS, e.g. (FooClass*)&buffer[1]. Without this refusal the
     * defect only shows when the object is touched: HardFault on ARMv6-M,
     * exclusive UNPREDICTABLE where RFC_ATOMIC becomes _Atomic. It costs one
     * mask and one branch, once per object. */
    if ((((uintptr_t)_this) & (uintptr_t)(_Alignof(ExecManagerClass) - 1u)) != 0u)
    {
        return;   /* integrity fica 0 -> TEST_Class reprova o objeto */
    }
    (void)setmem(_this, sizeof(ExecManagerClass), 0);

#if RFC_BUILD_LEVEL <= RFC_BUILD_HOM
    _this->className    = className;
    _this->classSize    = classSize;
    _this->classVersion = classVersion;
    /* MANDATORY clamp: historyDepth indexes history[EXECMANAGER_ACTIVE_DEPTH]
     * in RecordFailure. Without the ceiling, a class declaring a HISTORY_DEPTH
     * larger than the compiled depth writes OUTSIDE the array on every failure
     * -- and the build level now shrinks that array (TEST=half, HOM=1). */
    {
        uint8_t pedido = historyDepth ? historyDepth
                                      : (uint8_t)EXECMANAGER_ACTIVE_DEPTH;
        _this->historyDepth = (pedido > (uint8_t)EXECMANAGER_ACTIVE_DEPTH)
                            ? (uint8_t)EXECMANAGER_ACTIVE_DEPTH
                            : pedido;
    }
#else
    (void)className;
    (void)classSize;
    (void)classVersion;
    (void)historyDepth;
#endif

    _this->flags     = 0;
    _this->integrity = CLASS_INTEGRITY;   /* MUST precede appStatus (14.6) */
    _this->appStatus = CLASS_CREATED;
}

//------------------------------------------------------------------------------
void ExecManagerClass_Prepare(ExecManagerClass * _this)
{
    if ((_this == NULL) || (_this->integrity != CLASS_INTEGRITY))
    {
        return;
    }
#if RFC_BUILD_LEVEL <= RFC_BUILD_HOM
    if (_this->appStatus == CLASS_FAILED)   /* recovery: clear history */
    {
        _this->historyIndex = 0;
        _this->historyCount = 0;
    }
#endif
    _this->appStatus = CLASS_PREPARED;
}

//------------------------------------------------------------------------------
void ExecManagerClass_Run(ExecManagerClass * _this)
{
    if ((_this == NULL) || (_this->integrity != CLASS_INTEGRITY))
    {
        return;
    }
    if (_this->appStatus == CLASS_PREPARED)
    {
        _this->appStatus = CLASS_RUNNING;
    }
}

//------------------------------------------------------------------------------
void ExecManagerClass_Stop(ExecManagerClass * _this)
{
    if ((_this == NULL) || (_this->integrity != CLASS_INTEGRITY))
    {
        return;
    }
    if (_this->appStatus == CLASS_RUNNING)
    {
        _this->appStatus = CLASS_STOPPED;
    }
}

//------------------------------------------------------------------------------
void ExecManagerClass_Fail(
    ExecManagerClass * _this,
    uint32_t          failCode,
    uint32_t          timestamp)
{
    if ((_this == NULL) || (_this->integrity != CLASS_INTEGRITY))
    {
        return;
    }
#if RFC_BUILD_LEVEL <= RFC_BUILD_HOM
    if (_this->historyDepth != 0U)
    {
        _this->history[_this->historyIndex].failCode  = failCode;
        _this->history[_this->historyIndex].timestamp = timestamp;
        _this->historyIndex =
            (uint8_t)((_this->historyIndex + 1U) % _this->historyDepth);
        if (_this->historyCount < _this->historyDepth)
        {
            _this->historyCount++;
        }
    }
#else
    (void)failCode;
    (void)timestamp;
#endif
    _this->appStatus = CLASS_FAILED;
}

//------------------------------------------------------------------------------
void ExecManagerClass_Destroy(ExecManagerClass * _this)
{
    uint8_t isDynamic;

    if (_this == NULL)
    {
        return;
    }
    isDynamic = RFC_IsAllocDynamic(_this) ? 1U : 0U;
    (void)setmem(_this, sizeof(ExecManagerClass), 0);   /* integrity zeroed (14.6) */
    if (isDynamic != 0U)
    {
        /* OOPCPURE-DEVIATE: ALLOC-BIND -- the runtime takes the build-wide binding of Section 8.2.5; it binds no allocator of its own */
        FREE_CLASS(_this);
    }
}
