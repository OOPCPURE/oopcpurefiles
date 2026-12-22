//------------------------------------------------------------------------------
/**
 * @file    Class_TempProbe.c
 * @brief   TempProbe class implementation -- OOPCpure demo, DELIBERATELY MIS-NAMED.
 *
 * SPDX-License-Identifier: Zlib
 */
#include "Class_TempProbe.h"

//-----------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

CREATE_CLASS(TempProbe)

//------------------------------------------------------------------------------
METHOD_CREATE(TempProbe, uint8_t initState)
{
    ASSEST_Value(_this, NULL);
    INIT_CLASS(TempProbe);
    _this->state = initState;
    return(_this);
}

//------------------------------------------------------------------------------
METHOD_VOID_LIFECYCLE(TempProbe, Destroy)
{
    ASSEST_Lifecycle_Void(_this);
    _this->state = 0U;                        /* own fields first ... */
    ExecManagerClass_Destroy(&_this->base);   /* ... then base (Section 4.3, Appendix A) */
}

__EXTERN_C_END
