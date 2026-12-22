//------------------------------------------------------------------------------
/**
 * @file    Class_Counter.c
 * @brief   Implementation of CounterClass (OOPCpure Starter Kit example).
 *
 * SPDX-License-Identifier: Zlib
 */
#include "Class_Counter.h"

//-----------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

CREATE_CLASS(Counter)

//------------------------------------------------------------------------------
METHOD_CREATE(Counter, uint32_t step)
{
    ASSEST_Value(_this, NULL);
    INIT_CLASS(Counter);
    _this->value = 0;
    _this->step  = step;
    /* Create -> use: the object becomes operational immediately (-> RUNNING). */
    ExecManagerClass_Prepare(&_this->base);
    ExecManagerClass_Run(&_this->base);
    return(_this);
}

//------------------------------------------------------------------------------
METHOD(uint32_t, Counter, Increment)
{
    ASSEST_Ret(_this, 0);
    _this->value = _this->value + _this->step;
    return(_this->value);
}

//------------------------------------------------------------------------------
METHOD(uint32_t, Counter, Get)
{
    ASSEST_Ret(_this, 0);
    return(_this->value);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(Counter, Destroy)
{
    ASSEST_Lifecycle_Void(_this);
    _this->value = 0U;                        /* own fields first ... */
    _this->step  = 0U;
    ExecManagerClass_Destroy(&_this->base);   /* ... then base (Section 4.3, Appendix A) */
}

__EXTERN_C_END
