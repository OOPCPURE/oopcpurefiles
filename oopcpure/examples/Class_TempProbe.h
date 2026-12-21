//------------------------------------------------------------------------------
/**
 * @file    Class_TempProbe.h
 * @brief   TempProbe class -- demo of "Fix file names", shipped FIXED.
 *
 * This module is shipped in the state the demo produces. To replay
 * "OOPCpure: Fix file names" (Ctrl+Alt+O R), mangle it back to:
 *   - a lowercase file prefix       (class_ -> should be Class_);
 *   - a case-mangled include guard  (Class_TempProbeH);
 *   - case-mangled version macros   (TempProbeclass_VERSION);
 * but CORRECT framework macros (DECLARE_CLASS/CREATE_CLASS/...), so the
 * automated fix alone makes it fully conformant (rename + include rewrite +
 * guard/version normalization) with no manual step.
 *
 * SPDX-License-Identifier: Zlib
 */
#ifndef Class_TempProbeH
#define Class_TempProbeH

#define TempProbeClass_VERSION        1
#define TempProbeClass_HISTORY_DEPTH  1   /**< <= the depth compiled at HOM */

#include "RFC_OOP_C.h"

__EXTERN_C

//------------------------------------------------------------------------------
/**
 * @class  TempProbeClass
 * @brief  Temperature probe demo.
 * @par Lifecycle
 * CALL_CREATE -> _Destroy
 */
/* OOPCPURE-CLASSIFY: CLASS -- STEP 2 state-as-first-parameter; state object: the probe state, retained across calls */
/* OOPCPURE-REMEDIATE: NONE -- synthetic module: no legacy code under
   conversion, so no R5 catalog entry applies */
DECLARE_CLASS(TempProbe)
    uint8_t state;  /**< current state */
END_CLASS(TempProbe)

//------------------------------------------------------------------------------
/**
 * @brief  Create the TempProbe.
 * @param[in] initState  Initial state.
 * @return The instance.
 * @retval NULL  _this was NULL -- the ASSEST_Value guard rejected it.
 */
DECLARE_METHOD_CREATE(TempProbe, uint8_t initState)

//------------------------------------------------------------------------------
/**
 * @brief  Destroy the TempProbe.
 * @param[in] _this  TempProbe instance.
 */
DECLARE_METHOD_VOID_LIFECYCLE(TempProbe, Destroy)

__EXTERN_C_END

#endif /* Class_TempProbeH */
