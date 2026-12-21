//------------------------------------------------------------------------------
/**
 * @file    ExecManagerClass.h
 * @brief   ExecManagerClass -- OOPCpure root class (isolated from RFC_OOP_C.h).
 * @author  Celso de Oliveira <celso.olvra@oopcpure.com>
 * @date    2026-06-24
 * @version 1
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 *
 * @par !!! ALIGNMENT IS FIXED BY THE CPU CORE -- DO NOT EDIT, DO NOT MODIFY !!!
 * Every structure in this header uses the NATURAL alignment of the target core.
 * It is a correctness requirement, not a style choice, and it MUST NOT be
 * changed -- no @c \#pragma @c pack, no @c __attribute__((packed)), no
 * @c aligned() override, and no field reordering that places a narrower type
 * where a 4-byte member is expected.
 *
 * Reason, measured on 2026-08-10 (tools/oopc_cost.py, and the packing
 * experiment recorded in docs/OOPCpure_Comparativo_Exaustivo_2026-08-10.md):
 *   - @c integrity and @c appStatus are RFC_ATOMIC. Where that maps to
 *     @c _Atomic, a conforming compiler REJECTS the packed struct outright:
 *     "address argument to atomic operation must be a pointer to integer or
 *     pointer". Packing does not degrade the concurrent build -- it deletes it.
 *   - On ARMv6-M (Cortex-M0/M0+) an unaligned word access FAULTS; on ARM in
 *     general an unaligned exclusive access (LDREX/STREX) is UNPREDICTABLE.
 *   - The gain would be ZERO. Measured: @c pack(2) leaves sizeof unchanged at
 *     every build level, because the field order already removed the padding.
 *
 * Normative statement: Standard section 14.8 (Instance Alignment). Enforced by
 * case C07 of standard/conformance/oopc_conformance.c, which fails the build
 * if the alignment ever drops below 4.
 *
 * @par Role
 * Root control block embedded as the first field (@c base) of every derived
 * class. Defines @c AppStatus, the @c ExecManagerClass struct, the allocation
 * flags and the lifecycle API. Isolated from RFC_OOP_C.h (the macro
 * framework), which includes this header to obtain these symbols.
 *
 * @par Provenance
 * Identity and lifecycle-control lineage derive from the @c TExecManager of the
 * VNDBS metaheuristic (Celso de Oliveira, M.Sc. dissertation, UFMG, 2012): a lean
 * bit-flag state machine gated by a single-word self-control check. The @c integrity
 * canary here is the hardened descendant of that 2012 @c SELFCONTROL guard. The
 * safety evolutions (integrity, corruption-resistant @c AppStatus, atomics, failure
 * history, build-level scaling) are preserved unchanged from the OOPCpure root.
 *
 * @par Include order
 * RFC_OOP_C.h and ExecManagerClass.h are mutually dependent: this header needs
 * RFC_ATOMIC / CLASS_INTEGRITY / RFC_BUILD_LEVEL from RFC_OOP_C.h, and
 * RFC_OOP_C.h needs ExecManagerClass from here. Include guards make either
 * include order safe (RFC_OOP_C.h defines those primitives before including
 * this header).
 */

#ifndef ExecManagerClassH
#define ExecManagerClassH

#include "RFC_OOP_C.h"   /* primitives: RFC_ATOMIC, CLASS_INTEGRITY, build level */
__EXTERN_C

/*===========================================================================
 * AppStatus Enum (Control Values)
 * 32-bit patterns chosen to resist accidental assignment and bit-flip
 * corruption. Lower byte encodes RFC_BUILD_LEVEL via CLASS_INTEGRITY.
 *=========================================================================*/

/* The header the runtime consumes cannot use the runtime's own macros, and
   renaming AppStatus is a separate decision: it is public normative API, named
   in draft -02 and in -01, so it belongs to the owner and not to a migration.
   The deviation marker sits on the line right above the declaration on
   purpose -- it governs that line and the next, and nothing further. */
/* OOPCPURE-DEVIATE: DECLARE-TYPE -- circular: DECLARE_ENUM is defined in RFC_OOP_C.h, which includes THIS header before defining it */
typedef enum
{
    CLASS_CREATED  = 0x00000347UL, /* initialized  */
    CLASS_PREPARED = 0x00888347UL, /* operational  */
    CLASS_RUNNING  = 0x00AAA347UL, /* active       */
    CLASS_STOPPED  = 0x00555347UL, /* stopped      */
    CLASS_FAILED   = 0x00000666UL, /* failed       */
} AppStatus;

/*===========================================================================
 * ExecManagerClass (Root Struct)
 * MUST be the first field (@c base) of every derived class struct.
 *
 * MEASURED size (tools/oopc_cost.py; 32-bit ARM, EXECMANAGER_HISTORY_DEPTH=8).
 * Quote `sizeof`, never the sum of field widths: budgeting by field widths
 * under-reserves, because the struct is 4-byte aligned.
 *
 * The event history dominates the cost, so it is what the build level scales.
 * Field order groups the byte-sized members together: `flags` used to sit
 * before the pointer and cost 3 bytes of padding.
 *
 * ALIGNMENT: natural (4 B), and it MUST stay that way. Packing to 2 B would
 * misalign `integrity`/`appStatus`, which are RFC_ATOMIC -- on Cortex-M those
 * compile to LDREX/STREX, and an unaligned exclusive access is UNPREDICTABLE;
 * on ARMv6-M (Cortex-M0/M0+) an unaligned word access faults outright.
 *=========================================================================*/

#ifndef EXECMANAGER_HISTORY_DEPTH
#define EXECMANAGER_HISTORY_DEPTH  8   /* default; override before include */
#endif

/* Slots actually compiled in, per build level. The history is 8 B per slot and
 * dominates the object, so scaling it is what makes the four levels differ in
 * footprint -- before this, DEV/TEST/HOM were byte-identical and only PROD
 * trimmed, which meant homologation never exercised the memory profile that
 * production ships. Changing sizeof per level is safe because a level mismatch
 * is already caught at link time by the _Create build suffix. */
#if   RFC_BUILD_LEVEL == RFC_BUILD_DEV
    #define EXECMANAGER_ACTIVE_DEPTH  (EXECMANAGER_HISTORY_DEPTH)
#elif RFC_BUILD_LEVEL == RFC_BUILD_TEST
    #define EXECMANAGER_ACTIVE_DEPTH  ((EXECMANAGER_HISTORY_DEPTH + 1) / 2)
#elif RFC_BUILD_LEVEL == RFC_BUILD_HOM
    #define EXECMANAGER_ACTIVE_DEPTH  1
#else
    #define EXECMANAGER_ACTIVE_DEPTH  0
#endif

/* OOPCPURE-DEVIATE: DECLARE-TYPE -- same circularity as AppStatus above: DECLARE_STRUCT lives in RFC_OOP_C.h, which includes this header first */
typedef struct ExecManagerEvent
{
    uint32_t  failCode;
    uint32_t  timestamp;
} ExecManagerEvent;

/* The ROOT class cannot use DECLARE_CLASS: that macro embeds an
   ExecManagerClass as the base field, so declaring the root through it would be
   circular. This is the ONE hand-written class layout in the standard -- the
   checker rule exists precisely to catch every OTHER one, so the deviation is
   recorded here (reclassified and always counted), never silenced. */
/* OOPCPURE-DEVIATE: DECLARE_CLASS -- root class: DECLARE_CLASS embeds this very type as base (circular) */
typedef struct ExecManagerClass
{
    RFC_ATOMIC uint32_t  integrity;
    RFC_ATOMIC AppStatus appStatus;

#if RFC_BUILD_LEVEL <= RFC_BUILD_HOM
    const char * const * className;
    ExecManagerEvent     history[EXECMANAGER_ACTIVE_DEPTH];
    uint16_t             classSize;
    uint8_t              classVersion;
    uint8_t              historyDepth;
    RFC_ATOMIC uint8_t   historyIndex;
    RFC_ATOMIC uint8_t   historyCount;
#endif
    uint8_t              flags;      /* bit0 = RFC_FLAG_ALLOC_DYNAMIC */
} ExecManagerClass;

/*===========================================================================
 * Memory Flags
 *=========================================================================*/

#define RFC_FLAG_ALLOC_DYNAMIC  ((uint8_t)0x01U)

#define RFC_IsAllocDynamic(pb)  \
    (((pb)->flags & RFC_FLAG_ALLOC_DYNAMIC) != 0U)

#define RFC_SetAllocDynamic(pb) \
    ((pb)->flags |= RFC_FLAG_ALLOC_DYNAMIC)

/* OOPCPURE-DEVIATE: ARG-E -- NULL is valid input: the allocator failure passes unchanged to CALL_CREATE */
static inline void * RFC_MarkDynamic(void * pointer)
{
    if (pointer != NULL)
    {
        RFC_SetAllocDynamic((ExecManagerClass *)pointer);
    }
    return(pointer);
}

/*===========================================================================
 * ExecManagerClass_CheckingRunning
 * Returns 1 if the object is in an operational state.
 * MUST be called exclusively via TEST_Class.
 *=========================================================================*/

static inline uint8_t ExecManagerClass_CheckingRunning(
    ExecManagerClass * _this)
{
    return(!(
           (_this == NULL)
        || (_this->integrity != CLASS_INTEGRITY)
        || (_this->appStatus == CLASS_FAILED)
        || (_this->appStatus == CLASS_STOPPED)
        || (_this->appStatus == CLASS_CREATED) ));
}

/*===========================================================================
 * Lifecycle Function Prototypes -- implemented in ExecManagerClass.c.
 *=========================================================================*/

//------------------------------------------------------------------------------
/**
 * @brief  Initialize base fields. Called by INIT_CLASS.
 * @note   integrity MUST be written before appStatus (Section 14.6).
 */
void ExecManagerClass_Create(
    ExecManagerClass      * _this,
    const char * const   * className,
    uint16_t               classSize,
    uint8_t                classVersion,
    uint8_t                historyDepth);

//------------------------------------------------------------------------------
/** @brief Transition to CLASS_PREPARED (clears history if from CLASS_FAILED). */
void ExecManagerClass_Prepare(ExecManagerClass * _this);

//------------------------------------------------------------------------------
/** @brief Transition to CLASS_RUNNING from CLASS_PREPARED. */
void ExecManagerClass_Run(ExecManagerClass * _this);

//------------------------------------------------------------------------------
/** @brief Transition to CLASS_STOPPED from CLASS_RUNNING. */
void ExecManagerClass_Stop(ExecManagerClass * _this);

//------------------------------------------------------------------------------
/**
 * @brief  Transition to CLASS_FAILED. Records event in the history ring buffer.
 * @param  failCode   Application-defined failure code.
 * @param  timestamp  Value of the timestamp at the time of failure.
 */
void ExecManagerClass_Fail(
    ExecManagerClass * _this,
    uint32_t          failCode,
    uint32_t          timestamp);

//------------------------------------------------------------------------------
/**
 * @brief  Terminal operation. Zeroes the base via setmem.
 *         Calls FREE_CLASS if RFC_FLAG_ALLOC_DYNAMIC was set.
 * @note   Caller MUST set pointer to NULL after _Destroy (Section 14.5).
 */
void ExecManagerClass_Destroy(ExecManagerClass * _this);

/*===========================================================================
 * Platform timestamp (project-supplied)
 * Milliseconds since Unix epoch (or system start).
 *=========================================================================*/

extern uint32_t LinuxTimeStamp(void);

__EXTERN_C_END

#endif /* ExecManagerClassH */
