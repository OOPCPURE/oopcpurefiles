//------------------------------------------------------------------------------
/**
 * @file    Class_Counter.h
 * @brief   CounterClass -- minimal, CONFORMANT example of the OOPCpure Starter Kit.
 * @author  OOPCpure Laboratories
 * @version 1
 *
 * @par Objective
 * The "Hello, class" of OOPCpure: a counter with a complete life cycle
 * (Create -> Increment/Get -> Destroy). It compiles, runs (test_counter.c) and
 * passes the canonical checker (0 findings). Use it as a starting point.
 *
 * SPDX-License-Identifier: Zlib
 */
#ifndef Class_CounterH
#define Class_CounterH

#define CounterClass_VERSION        1   /**< layout (>=1) */
#define CounterClass_HISTORY_DEPTH  1   /**< <= the depth compiled at HOM */

#include "RFC_OOP_C.h"

__EXTERN_C

//------------------------------------------------------------------------------
/**
 * @class  CounterClass
 * @brief  uint32_t counter with a configurable step.
 * @par Lifecycle
 * CALL_CREATE -> _Prepare -> _Run -> _Stop
 */

/* OOPCPURE-CLASSIFY: CLASS -- STEP 2 state-as-first-parameter; state
   object: value and step, retained across calls */
/* OOPCPURE-REMEDIATE: NONE -- synthetic module: no legacy code under
   conversion, so no R5 catalog entry applies */
DECLARE_CLASS(Counter)
    uint32_t value;     /**< accumulated value        */
    uint32_t step;      /**< increment per Increment  */
END_CLASS(Counter)

//------------------------------------------------------------------------------
/**
 * @brief Creates a counter with step @p step.
 * @return The instance.
 * @retval NULL  _this was NULL -- the ASSEST_Value guard rejected it.
 */
DECLARE_METHOD_CREATE(Counter, uint32_t step)

//------------------------------------------------------------------------------
/**
 * @brief Adds @c step to the value.
 * @return The new value.
 * @param[in] _this  Counter instance.
 * @retval 0  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(uint32_t, Counter, Increment)

//------------------------------------------------------------------------------
/**
 * @brief Current value.
 * @return The value.
 * @param[in] _this  Counter instance.
 * @retval 0  Inoperative object -- the ASSEST_Ret guard rejected it.
 */
DECLARE_METHOD(uint32_t, Counter, Get)

//------------------------------------------------------------------------------
/** @brief Shuts down the instance (-> STOPPED/DESTROYED). */
DECLARE_METHOD_VOID_LIFECYCLE(Counter, Destroy)

__EXTERN_C_END

#endif /* Class_CounterH */
