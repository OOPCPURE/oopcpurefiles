//------------------------------------------------------------------------------
/**
 * @file    Class_Ui.c
 * @brief   Ui class implementation -- OOPCpure skeleton.
 *
 * SPDX-License-Identifier: Zlib
 */
#include "Class_Ui.h"

//-----------------------------------------------------------------------------------
/* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

CREATE_CLASS(Ui)

//------------------------------------------------------------------------------
METHOD_CREATE(Ui)
{
    ASSEST_Value(_this, NULL);
    INIT_CLASS(Ui);
    return(_this);
}

//------------------------------------------------------------------------------
METHOD_VOID(Ui, Poke, uint8_t * buf)
{
    ASSEST_Void(_this);

    if (buf != NULL)
    {
        _this->state = *buf;
    }
}

__EXTERN_C_END
