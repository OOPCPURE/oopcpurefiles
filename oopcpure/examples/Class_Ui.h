//------------------------------------------------------------------------------
/**
 * @file    Class_Ui.h
 * @brief   Ui class -- OOPCpure skeleton (file-naming remediation example).
 *
 * SPDX-License-Identifier: Zlib
 */
#ifndef Class_UiH
#define Class_UiH

#define UiClass_VERSION        1
#define UiClass_HISTORY_DEPTH  1   /**< <= the depth compiled at HOM */

#include "RFC_OOP_C.h"

__EXTERN_C

//------------------------------------------------------------------------------
/**
 * @class  UiClass
 * @brief  User-interface sample.
 * @par Lifecycle
 * CALL_CREATE -> _Destroy
 */
/* OOPCPURE-CLASSIFY: CLASS -- STEP 2 state-as-first-parameter; state object: the interface state, retained across calls */
/* OOPCPURE-REMEDIATE: NONE -- synthetic module: no legacy code under
   conversion, so no R5 catalog entry applies */
DECLARE_CLASS(Ui)
    uint8_t state;  /**< current state */
END_CLASS(Ui)

//------------------------------------------------------------------------------
/**
 * @brief  Create the Ui.
 * @return The instance.
 * @retval NULL  _this was NULL -- the ASSEST_Value guard rejected it.
 */
DECLARE_METHOD_CREATE(Ui)

//------------------------------------------------------------------------------
/**
 * @brief  Write to the buffer.
 * @param[in] _this  Ui instance.
 * @param[out] buf  Destination buffer.
 */
DECLARE_METHOD_VOID(Ui, Poke, uint8_t * buf)

__EXTERN_C_END

#endif /* Class_UiH */
