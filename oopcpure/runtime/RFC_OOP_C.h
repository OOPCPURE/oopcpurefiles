//------------------------------------------------------------------------------
/**
 * @file    RFC_OOP_C.h
 * @brief   OOPCpure (Object-Oriented Programming for Pure C) -- Runtime Header
 * @author  Celso de Oliveira <celso.olvra@oopcpure.com>
 * @version 4
 *
 * @par Standard
 * This file implements the macros, types, and inline functions defined by
 * OOPCpure -- the OOPCpure standard, by OOPCpure Laboratories, for
 * object-oriented programming in pure C17 (ISO/IEC 9899:2018, also known as
 * C18); C23 is supported where available
 * (OOPCpure draft series, draft-oopcpure-oop-c-04). This document/runtime
 * defines ONLY the OOPCpure standard; refactoring/migration rules live in a
 * separate companion specification.
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 *
 * Project: OOPCpure  -- https://www.oopcpure.com  <talkwithus@oopcpure.com>
 * Company: OOPCpure Laboratories
 *          -- https://www.oopcpurelaboratories.com
 *          <celso.olvra@oopcpure.com>
 *
 * @par !!! ALIGNMENT IS FIXED BY THE CPU CORE -- DO NOT EDIT, DO NOT MODIFY !!!
 * Class structures built by these macros inherit the natural alignment of
 * ExecManagerClass and MUST keep it: no packing, no aligned() override. See
 * ExecManagerClass.h for the measured reasons and Standard section 14.8 for the
 * normative statement. An instance MUST also be PLACED at a suitably aligned
 * address; ExecManagerClass_Create refuses one that is not.
 *
 * @par Usage
 * Include this file in every class header, AFTER defining MALLOC_CLASS
 * and FREE_CLASS if overriding the defaults (Rule 18).
 *
 *   #define MALLOC_CLASS(n)  pvPortMalloc(n)   // FreeRTOS example
 *   #define FREE_CLASS(p)    vPortFree(p)
 *   #include "RFC_OOP_C.h"
 */

#ifndef RFC_OOP_C_H
#define RFC_OOP_C_H

#include <stdint.h>
#include <stddef.h>     /* offsetof -- required by ADOPT_CLASS */
#include "DataTypeLib.h" /* provides the libc-free mem/str family + setmem/memset -> Setmem */

__EXTERN_C

/*===========================================================================
 * Section 9 -- Build Levels
 * RFC_BUILD_LEVEL controls which fields are compiled into ExecManagerClass.
 * Must be uniform across all modules in the same binary (Rule 16 link-time).
 *=========================================================================*/

/* Measured cost of ExecManagerClass, 32-bit ARM (Cortex-M0+ and Cortex-M33,
 * the same), EXECMANAGER_HISTORY_DEPTH=8 -- reproduce with
 * tools/conversor/medidor/oopc_cost.py, which is the source of these numbers.
 * The event history is 8 B per slot and dominates the object, so it is what
 * the level scales: 8 / 4 / 1 / 0 slots compiled in (EXECMANAGER_ACTIVE_DEPTH
 * in ExecManagerClass.h). Each level below PROD therefore costs memory, and
 * homologation runs the memory profile closest to production. The levels also
 * differ in the _Create link suffix, in the low byte of CLASS_INTEGRITY, and in
 * checker strictness (HOM/PROD promote MISRA-Required to error). */
#define RFC_BUILD_DEV   0  /* all resources active   -- sizeof base 84 B */
#define RFC_BUILD_TEST  1  /* full diagnostics       -- sizeof base 52 B */
#define RFC_BUILD_HOM   2  /* history active         -- sizeof base 28 B */
#define RFC_BUILD_PROD  3  /* minimum                -- sizeof base 12 B */

#ifndef RFC_BUILD_LEVEL
    #define RFC_BUILD_LEVEL  RFC_BUILD_DEV
#endif

#ifdef RFC_PROJECT_BUILD_LEVEL
    _Static_assert(
      RFC_BUILD_LEVEL == RFC_PROJECT_BUILD_LEVEL,
      "RFC_BUILD_LEVEL inconsistent across modules");
#endif

/*---------------------------------------------------------------------------
 * Section 6.1 -- Build Level Suffix
 * Appended to _Create function names to detect link-time mismatches.
 *-------------------------------------------------------------------------*/

#if   RFC_BUILD_LEVEL == RFC_BUILD_DEV
    #define RFC_BUILD_SUFFIX  _DEV
#elif RFC_BUILD_LEVEL == RFC_BUILD_TEST
    #define RFC_BUILD_SUFFIX  _TEST
#elif RFC_BUILD_LEVEL == RFC_BUILD_HOM
    #define RFC_BUILD_SUFFIX  _HOM
#elif RFC_BUILD_LEVEL == RFC_BUILD_PROD
    #define RFC_BUILD_SUFFIX  _PROD
#else
/* NOTE: THE #else IS THE POINT, and its absence was measured on 2026-10-09.
   The chain above had none, and the #ifndef further up covers only an
   UNDEFINED RFC_BUILD_LEVEL (it falls back to DEV). A fifth DEFINED value --
   `-DRFC_BUILD_LEVEL=4` -- left RFC_BUILD_SUFFIX undefined, and
   RFC_CREATE_FN then emitted `CN_CreateRFC_BUILD_SUFFIX`: literally the
   obscure symbol the comment below says the two-level indirection exists to
   avoid. The build succeeded and the link failed with a name nobody could
   trace back to here. */
    #error "RFC_OOP_C.h: RFC_BUILD_LEVEL is not one of RFC_BUILD_DEV/_TEST/_HOM/_PROD (Section 9). Leaving it unresolved would emit the symbol CN_CreateRFC_BUILD_SUFFIX and fail at link with a name that does not point back to the cause."
#endif

/*---------------------------------------------------------------------------
 * RFC_BUILD_SUFFIX expansion helpers (two-level indirection).
 * ## does not expand macros before concatenation; the helper forces
 * RFC_BUILD_SUFFIX to expand first so that e.g. CN##_Create##_DEV
 * is produced instead of CN##_CreateRFC_BUILD_SUFFIX.
 *-------------------------------------------------------------------------*/
#define _RFC_SFX2(CN, SFX)  CN##_Create##SFX
#define _RFC_SFX1(CN, SFX)  _RFC_SFX2(CN, SFX)
//------------------------------------------------------------------------------
/** @brief Expands to CN##_Create##<resolved suffix>, e.g. Foo_Create_DEV */
#define RFC_CREATE_FN(CN)   _RFC_SFX1(CN, RFC_BUILD_SUFFIX)

/*===========================================================================
 * Section 7 -- RFC_ATOMIC
 * Maps to the _Atomic qualifier (introduced in C11, retained in C17) or to
 * empty, depending on RFC_SINGLE_THREAD.
 *=========================================================================*/

#ifdef RFC_SINGLE_THREAD
    #define RFC_ATOMIC         /* no overhead */
#else
    #define RFC_ATOMIC _Atomic /* LDREX/STREX on Cortex-M */
#endif

/*===========================================================================
 * Section 8 -- Memory Allocation Macros (Rule 18)
 * Define MALLOC_CLASS and FREE_CLASS BEFORE #include "RFC_OOP_C.h"
 * to override the defaults (e.g. pvPortMalloc for FreeRTOS).
 *=========================================================================*/

#ifndef MALLOC_CLASS
    #define MALLOC_CLASS(n)  malloc(n)
    #include <stdlib.h>
#endif

#ifndef FREE_CLASS
    #define FREE_CLASS(p)    if(p){free(p);(p)=NULL;}else{}
#endif

/*===========================================================================
 * Section 7 -- CLASS_INTEGRITY
 * Structural Control Value: 0x55AA upper word + RFC_BUILD_LEVEL lower byte.
 * DEV=0x55AA0000  TEST=0x55AA0001  HOM=0x55AA0002  PROD=0x55AA0003
 * MUST NOT be relied upon as a security boundary (Section 14.1).
 *=========================================================================*/

#define CLASS_INTEGRITY \
    (0x55AA0000UL | (uint32_t)RFC_BUILD_LEVEL)

/*===========================================================================
 * Root class isolated in ExecManagerClass.h
 * AppStatus, ExecManagerClass (root struct), the memory flags, RFC_MarkDynamic,
 * ExecManagerClass_CheckingRunning and the lifecycle prototypes live in
 * ExecManagerClass.h. It is included here (after CLASS_INTEGRITY) because the
 * macros below depend on those symbols; include guards make the mutual
 * RFC_OOP_C.h <-> ExecManagerClass.h dependency order-safe.
 *=========================================================================*/

#include "ExecManagerClass.h"

/*===========================================================================
 * Section 7 -- Validation Macros
 *=========================================================================*/

//------------------------------------------------------------------------------
/** TEST_Class: fails if object is NULL, corrupt, or not in an operational state. */
#define TEST_Class(TC)                \
    (  !(TC)                          \
    || (TC)->base.integrity           \
           != CLASS_INTEGRITY         \
    || !ExecManagerClass_CheckingRunning(\
           &(TC)->base))

//------------------------------------------------------------------------------
/**
 * TEST_ClassIntegrity: fails only on NULL or corrupt integrity.
 * Use this in lifecycle methods (_Prepare, _Run, _Stop, _Fail, _Destroy)
 * where the operational state is intentionally being changed.
 */
#define TEST_ClassIntegrity(TC)       \
    (  !(TC)                          \
    || (TC)->base.integrity != CLASS_INTEGRITY)

#define TEST_ClassType(TC, Cls)       \
    (  TEST_Class(TC)                 \
    || (TC)->base.className           \
           != &className_##Cls##Class)

#define TEST_Value(v)           (!(v))

//------------------------------------------------------------------------------
/** For regular methods -- verifies object is operational. */
#define ASSEST_Ret(tc, y)       if(TEST_Class(tc)) return(y)
#define ASSEST_Void(tc)         if(TEST_Class(tc)) return

//------------------------------------------------------------------------------
/** For lifecycle methods -- verifies only integrity, not operational state. */
#define ASSEST_Lifecycle_Ret(tc, y)  if(TEST_ClassIntegrity(tc)) return(y)
#define ASSEST_Lifecycle_Void(tc)    if(TEST_ClassIntegrity(tc)) return

#define ASSEST_RetType(tc,c,y)  \
        if(TEST_ClassType(tc,c)) return(y)
#define ASSEST_VoidType(tc,c)   \
        if(TEST_ClassType(tc,c)) return
#define ASSEST_Value(v,y)       if(TEST_Value(v)) return(y)
#define ASSEST_ValueVoid(v)     if(TEST_Value(v)) return

/*---------------------------------------------------------------------------
 * Section 7 -- Argument validation (functions WITHOUT a _this object)
 * For free functions that have no class instance to validate: R4 hardware
 * adapters, value-type helpers and plain utilities. These check arguments only
 * (NULL pointers, preconditions, numeric ranges); no ExecManagerClass integrity
 * is involved. Same early-return style as the method ASSEST macros -- use as
 * the first statement(s) of the function body.
 *
 * Usage:
 *   int  Hal_Read(uint8_t pin)         { ASSEST_Arg(pin < 28, -1); ... }
 *   void Hal_Listen(uint8_t pin, Cb f) { ASSEST_ArgPtrVoid(f);     ... }
 *-------------------------------------------------------------------------*/

//------------------------------------------------------------------------------
/** TEST_Null: true when pointer p is NULL (failure condition). */
#define TEST_Null(p)              ((p) == NULL)

//------------------------------------------------------------------------------
/** TEST_NotRange: true when v is outside the inclusive range [lo, hi]. */
#define TEST_NotRange(v, lo, hi)  ((v) < (lo) || (v) > (hi))

/* Return-a-value variants (use in functions that return a value). */
//------------------------------------------------------------------------------
/** ASSEST_Arg: return y unless precondition cond holds. */
#define ASSEST_Arg(cond, y)            if(!(cond))                  return(y)
//------------------------------------------------------------------------------
/** ASSEST_ArgPtr: return y if pointer p is NULL. */
#define ASSEST_ArgPtr(p, y)            if(TEST_Null(p))             return(y)
//------------------------------------------------------------------------------
/** ASSEST_ArgRange: return y if v is outside [lo, hi]. */
#define ASSEST_ArgRange(v, lo, hi, y)  if(TEST_NotRange(v, lo, hi)) return(y)

/* Return-void variants (use in void functions). */
//------------------------------------------------------------------------------
/** ASSEST_ArgVoid: return unless precondition cond holds. */
#define ASSEST_ArgVoid(cond)           if(!(cond))                  return
//------------------------------------------------------------------------------
/** ASSEST_ArgPtrVoid: return if pointer p is NULL. */
#define ASSEST_ArgPtrVoid(p)           if(TEST_Null(p))             return
//------------------------------------------------------------------------------
/** ASSEST_ArgRangeVoid: return if v is outside [lo, hi]. */
#define ASSEST_ArgRangeVoid(v, lo, hi) if(TEST_NotRange(v, lo, hi)) return

/*===========================================================================
 * Section 5 -- Utility Macros
 *=========================================================================*/

/* setmem(dest, size, val) is provided by DataTypeLib.h, routed to the libc-free
 * LibVnd Setmem primitive (single-master, 2026-07-20). No <string.h> dependency. */

//------------------------------------------------------------------------------
/** SIZEOF -- sizeof with uint16_t cast */
#define SIZEOF(x)   ((uint16_t)(sizeof(x)))

/*===========================================================================
 * Section 5 -- Class Macros
 *
 * Usage in Class_Foo.h:
 *   #define FooClass_VERSION        1
 *   #define FooClass_HISTORY_DEPTH  4
 *   DECLARE_CLASS(Foo)
 *       uint32_t myField;
 *   END_CLASS(Foo)
 *
 * Usage in Class_Foo.c:
 *   CREATE_CLASS(Foo)
 *=========================================================================*/

/* RFC_ASSERT_HISTORY_FITS -- a per-class HISTORY_DEPTH larger than the depth
 * actually compiled in would make ExecManagerClass_RecordFailure index PAST the
 * end of history[]: one out-of-bounds write per recorded failure. The runtime
 * also clamps, but the build should refuse rather than silently truncate.
 * At PROD there is no history at all, so the check does not apply. */
#if RFC_BUILD_LEVEL <= RFC_BUILD_HOM
    #define RFC_ASSERT_HISTORY_FITS(CN)                                   \
    _Static_assert(CN##Class_HISTORY_DEPTH <= EXECMANAGER_ACTIVE_DEPTH, \
        #CN "_HISTORY_DEPTH exceeds the depth compiled at this build "  \
        "level (see EXECMANAGER_ACTIVE_DEPTH)");
#else
    #define RFC_ASSERT_HISTORY_FITS(CN)   /* no history at PROD */
#endif

/* DECLARE_CLASS -- opens struct + declares externs + static asserts */
#define DECLARE_CLASS(CN)                           \
    extern const char * const                       \
        className_##CN##Class;                      \
    extern const uint16_t                           \
        classSize_##CN##Class;                      \
    extern const uint8_t                            \
        classVersion_##CN##Class;                   \
    extern RFC_ATOMIC uint32_t                      \
        classTimestamp_##CN##Class;                 \
    _Static_assert(CN##Class_VERSION >= 1,          \
        #CN "_VERSION must be >= 1");               \
    _Static_assert(CN##Class_HISTORY_DEPTH >= 1,    \
        #CN "_HISTORY_DEPTH must be >= 1");         \
    RFC_ASSERT_HISTORY_FITS(CN)                     \
    typedef struct CN##Class {                      \
        ExecManagerClass  base;

/* END_CLASS -- closes struct */
#define END_CLASS(CN)   } CN##Class;

/*
 * ============================================================================
 * NON-CLASS TYPES -- Section 5.2 (struct, union, enum)
 * ============================================================================
 * These declare INERT DATA: an aggregate carried between functions, with no
 * lifecycle, no identity and no integrity. They are derived from the class
 * form deliberately -- same shape, same suffix discipline -- and they omit,
 * also deliberately, every class CONTROL:
 *
 *   no ExecManagerClass base    -> no integrity, no status, no lifecycle
 *   no class metadata externs   -> no runtime type identity
 *   no HISTORY_DEPTH            -> no event history
 *   no CREATE_CLASS/INIT_CLASS  -> nothing to define in the .c
 *   no METHOD/ASSEST            -> operations on these are not methods
 *                                  (Section 6) and are inlined into the caller
 *
 * The suffix is what makes the absence VISIBLE at the point of use:
 * CounterClass is an object; CounterStruct is bytes. A reader who sees the
 * suffix knows, without opening the header, which guarantees do NOT apply.
 *
 * A struct that crosses a serialization boundary (storage, wire, IPC) SHOULD
 * define <SN>Struct_VERSION and verify it before reading -- Section 11. The
 * class machinery cannot do this for a non-class type, and the hazard of a
 * layout read with the wrong version (Section 14.4) does not go away just
 * because the type has no base.
 */

/* DECLARE_STRUCT -- opens a plain data struct (no base, no metadata) */
#define DECLARE_STRUCT(SN)  typedef struct SN##Struct {

/* END_STRUCT -- closes it */
#define END_STRUCT(SN)      } SN##Struct;

/* DECLARE_UNION -- opens a union: OVERLAPPING storage, one member live */
#define DECLARE_UNION(UN)   typedef union UN##Union {

/* END_UNION -- closes it */
#define END_UNION(UN)       } UN##Union;

/* DECLARE_ENUM -- opens an enumeration of named constants */
#define DECLARE_ENUM(EN)    typedef enum EN##Enum {

/* END_ENUM -- closes it */
#define END_ENUM(EN)        } EN##Enum;

/*
 * DECLARE_ENUM_ANONYMOUS -- Section 5.3: a CONSTANT SET.
 *
 * Named integer constants with NO type identity. It takes no argument,
 * because there is no name to take: appending a suffix would describe a type
 * that nobody declares an object of, and inventing a name would attach an
 * identity the material does not declare.
 *
 * The pair carries the braces, exactly as DECLARE_STRUCT / END_STRUCT do.
 * MUST NOT be used where a typedef names the type -- that case is
 * DECLARE_ENUM (Section 5.3.2).
 *
 * NOTE: The pair also makes the EMPTY declaration decidable: a bare `enum {`
 * followed by `};` is indistinguishable from any other brace pair, while
 * DECLARE_ENUM_ANONYMOUS immediately followed by END_ENUM_ANONYMOUS is one
 * two-line pattern. C17 requires at least one enumerator, so the empty form
 * is a constraint violation and MUST NOT be emitted (Section 5.3.4).
 */
#define DECLARE_ENUM_ANONYMOUS   enum {

/* END_ENUM_ANONYMOUS -- closes it */
#define END_ENUM_ANONYMOUS       };

/*
 * ADOPT_CLASS(CN, EXISTING) -- Section 8.x (adopted class; EXPERIMENTAL/PROPOSED)
 * Adopt a PRE-EXISTING C struct EXISTING (e.g. a third-party/kernel object of
 * fixed ABI) as the OOPCpure class CN##Class, instead of DECLARE_CLASS defining a
 * new struct. Requires EXISTING to carry `ExecManagerClass base` at offset 0
 * (directly, or via an ABI-preserving union-alias exposing `.base`). Emits the
 * same class-metadata externs + Rule-16 asserts as DECLARE_CLASS (minus the struct
 * body), plus a hard offset-0 guarantee. Lets the object itself be the METHOD
 * `_this` (literal fidelity) without flattening/breaking ABI. Pair with
 * CREATE_CLASS(CN) in the .c; NO END_CLASS. Publication gated (leadership/SI).
 *
 * GATING (2026-07-20): this is the SINGLE master runtime header (there is now only
 * one RFC_OOP_C.h, in OopCPure/standard/). Because the ADOPT_CLASS idiom is
 * experimental and its publication is gated, it is compiled ONLY when the consumer
 * defines RFC_ENABLE_ADOPT_CLASS (the RT-Thread builds pass -DRFC_ENABLE_ADOPT_CLASS;
 * the 6 PoCs, the crypto KATs and any public/reference build do NOT, so the idiom stays
 * inert for them -- functionally identical to the pre-consolidation reference copy
 * that omitted the block). Do NOT enable it by default. See
 * docs/OOPCpure_B5_MISRA_Confronto.md Sec.8.4.
 */
#ifdef RFC_ENABLE_ADOPT_CLASS
#define ADOPT_CLASS(CN, EXISTING)                       \
    typedef EXISTING CN##Class;                         \
    extern const char * const                           \
        className_##CN##Class;                          \
    extern const uint16_t                               \
        classSize_##CN##Class;                          \
    extern const uint8_t                                \
        classVersion_##CN##Class;                       \
    extern RFC_ATOMIC uint32_t                          \
        classTimestamp_##CN##Class;                     \
    _Static_assert(CN##Class_VERSION >= 1,              \
        #CN "_VERSION must be >= 1");                   \
    _Static_assert(CN##Class_HISTORY_DEPTH >= 1,        \
        #CN "_HISTORY_DEPTH must be >= 1");             \
    RFC_ASSERT_HISTORY_FITS(CN)                         \
    _Static_assert(offsetof(CN##Class, base) == 0,      \
        #CN "Class must carry ExecManagerClass base at offset 0")
#endif /* RFC_ENABLE_ADOPT_CLASS */

/* CREATE_CLASS -- defines global class symbols; place in Class_Foo.c */
#define CREATE_CLASS(CN)                            \
    const char * const                              \
        className_##CN##Class = #CN "Class";        \
    const uint16_t                                  \
        classSize_##CN##Class = SIZEOF(CN##Class);  \
    const uint8_t                                   \
        classVersion_##CN##Class = CN##Class_VERSION;\
    RFC_ATOMIC uint32_t                             \
        classTimestamp_##CN##Class = 0;

/* INIT_CLASS -- MUST be first statement in METHOD_CREATE */
#define INIT_CLASS(CN)                              \
    ExecManagerClass_Create(                         \
        &_this->base,                               \
        &className_##CN##Class,                     \
        classSize_##CN##Class,                      \
        classVersion_##CN##Class,                   \
        CN##Class_HISTORY_DEPTH)

/* CLASS_SIZE / CLASS_VERSION / CLASS_TIMESTAMP -- accessor macros */
#define CLASS_SIZE(CN)       (classSize_##CN##Class)
#define CLASS_VERSION(CN)    (classVersion_##CN##Class)
#define CLASS_TIMESTAMP(CN)  (classTimestamp_##CN##Class)

/*===========================================================================
 * Section 5.1 -- Variadic Comma Elision (portability)
 *
 * The METHOD family appends the caller's argument list after the mandatory
 * `_this` parameter. When that list is empty the separating comma MUST
 * disappear, otherwise the expansion yields `Foo_Bar(FooClass * _this,)`.
 *
 * C23 (ISO/IEC 9899:2024) standardises __VA_OPT__ for exactly this purpose.
 * The baseline of this standard is C17 (ISO/IEC 9899:2018, also known as
 * C18), which offers no conforming mechanism, so a per-toolchain fallback is
 * REQUIRED. RFC_PARAMS(FIRST, ...) expands to `FIRST, <args>` when the
 * argument list is non-empty and to `FIRST` alone when it is empty:
 *
 *   C23 or later ............. __VA_OPT__   (standard)
 *   MSVC /Zc:preprocessor .... __VA_OPT__   (conforming preprocessor)
 *   GCC >= 8 / Clang >= 6 .... __VA_OPT__   (accepted as an extension in
 *                                            every -std mode, C17 included)
 *   MSVC traditional ......... , __VA_ARGS__ (legacy comma elision)
 *
 * IMPORTANT -- the GNU `, ##__VA_ARGS__` idiom is deliberately NOT used here.
 * It only elides the comma when the `##` sits in the very macro that receives
 * the caller's `...`; routed through a helper it fails and the expansion
 * becomes `Foo_Bar(FooClass * _this,)`. Verified with `-E` on BOTH Clang 19
 * and GCC 8.1 under -std=c17, for the two helper shapes HELPER(__VA_ARGS__)
 * and HELPER(FIRST, __VA_ARGS__). __VA_OPT__ survives the helper on every
 * toolchain in the table above, so it is the single mechanism used.
 *
 * The GCC >= 8 / Clang >= 6 floor matches the minimum versions this standard
 * already requires (Section 6.2). A toolchain outside this set MUST provide
 * one of the mechanisms above; an integrator MAY predefine RFC_PARAMS to
 * override the detection below.
 *=========================================================================*/

#ifndef RFC_PARAMS
    #if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 202311L)
    /* C23 and later: __VA_OPT__ is standard, and no vendor floor applies. */
    #define RFC_PARAMS(FIRST, ...) FIRST __VA_OPT__(,) __VA_ARGS__

    /*-- VENDOR BRANCHES COME BEFORE THE GCC/Clang ONE, and the order is
         load-bearing: IAR 9.x and ARM Compiler 6 are Clang-based and define
         __clang__, so a shared `__clang_major__ >= 6` branch would swallow
         them and apply CLANG's floor instead of THEIRS. Table 8 states a
         floor per toolchain; applying the wrong one accepts a compiler the
         standard does not. Each vendor branch therefore decides on its own
         and falls to #error below its floor -- never through to Clang. ----*/
    #elif defined(__IAR_SYSTEMS_ICC__)
    /* IAR Embedded Workbench -- Table 8 floor: 9.x.
       __VER__ is Mmmrrrr (9.10.1 -> 9010001), so 9.0 is 9000000. */
        #if defined(__VER__) && (__VER__ >= 9000000)
        #define RFC_PARAMS(FIRST, ...) FIRST __VA_OPT__(,) __VA_ARGS__
        #else
        #error "RFC_OOP_C.h: IAR below the 9.x floor Section 6.2 Table 8 states for __VA_OPT__ -- upgrade, or predefine RFC_PARAMS(FIRST, ...) explicitly."
        #endif
    #elif defined(__ARMCC_VERSION)
    /* ARM Compiler 6 (armclang) -- Table 8 floor: 6.14.
       __ARMCC_VERSION is PVVVbbb (6.14 -> 6140000). */
        #if (__ARMCC_VERSION >= 6140000)
        #define RFC_PARAMS(FIRST, ...) FIRST __VA_OPT__(,) __VA_ARGS__
        #else
        #error "RFC_OOP_C.h: ARM Compiler below the 6.14 floor Section 6.2 Table 8 states for __VA_OPT__ -- upgrade, or predefine RFC_PARAMS(FIRST, ...) explicitly."
        #endif

    #elif defined(_MSVC_TRADITIONAL) && (_MSVC_TRADITIONAL == 0)
    /* MSVC conforming preprocessor (the default in C mode).
       Table 8 states a 19.25 floor, and _MSC_VER >= 1925 is its form: the
       previous revision of this branch tested only _MSVC_TRADITIONAL == 0,
       so a /Zc:preprocessor build older than 19.25 entered the __VA_OPT__
       path with nothing to flag it. */
        #if defined(_MSC_VER) && (_MSC_VER >= 1925)
        #define RFC_PARAMS(FIRST, ...) FIRST __VA_OPT__(,) __VA_ARGS__
        #else
        #error "RFC_OOP_C.h: MSVC conforming preprocessor below the 19.25 floor Section 6.2 Table 8 states for __VA_OPT__ -- upgrade, use /Zc:preprocessor- for the traditional path, or predefine RFC_PARAMS(FIRST, ...)."
        #endif
    #elif (defined(__clang__) && (__clang_major__ >= 6)) || \
        (defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 8))
    /* GCC/Clang expose __VA_OPT__ as an extension even under -std=c17. */
    #define RFC_PARAMS(FIRST, ...) FIRST __VA_OPT__(,) __VA_ARGS__
    #elif defined(_MSC_VER)
    /* MSVC traditional preprocessor: elides the comma on its own, any
       version -- the one Table 8 row whose mechanism is NOT __VA_OPT__. */
    #define RFC_PARAMS(FIRST, ...) FIRST , __VA_ARGS__
    #else
    #error "RFC_OOP_C.h: no variadic comma-elision mechanism detected for this toolchain -- define RFC_PARAMS(FIRST, ...) explicitly (see Section 5.1)."
    #endif
#endif

/*===========================================================================
 * Section 6 -- Method Macros (draft-01)
 *
 * METHOD macros expand to the function signature ONLY. The opening brace is
 * written by the developer on the next line (visible to IDEs/LSP), and the
 * ASSEST guard -- carrying the default-return value -- is the first body
 * statement. The default-return value therefore never appears in the macro
 * signature.
 *
 * Usage:
 *   DECLARE_METHOD(uint32_t, Counter, Increment, uint32_t step)
 *   METHOD(uint32_t, Counter, Increment, uint32_t step)
 *   {
 *       ASSEST_Ret(_this, 0);
 *       // body
 *       return(_this->count);
 *   }
 *=========================================================================*/

#define DECLARE_METHOD(Ret, CN, Mth, ...)           \
    Ret CN##_##Mth(                            \
        RFC_PARAMS(CN##Class * _this, __VA_ARGS__));

#define DECLARE_METHOD_VOID(CN, Mth, ...)           \
    void CN##_##Mth(                           \
        RFC_PARAMS(CN##Class * _this, __VA_ARGS__));

//------------------------------------------------------------------------------
/** DECLARE_METHOD_VOID_LIFECYCLE -- use with METHOD_VOID_LIFECYCLE */
#define DECLARE_METHOD_VOID_LIFECYCLE(CN, Mth, ...) \
    void CN##_##Mth(                           \
        RFC_PARAMS(CN##Class * _this, __VA_ARGS__));

#define DECLARE_METHOD_CREATE(CN, ...)              \
    CN##Class *                                     \
    RFC_CREATE_FN(CN)(                              \
        RFC_PARAMS(CN##Class * _this, __VA_ARGS__));

#define METHOD(Ret, CN, Mth, ...)                   \
    Ret CN##_##Mth(                            \
        RFC_PARAMS(CN##Class * _this, __VA_ARGS__))
/* First body statement MUST be: ASSEST_Ret(_this, defaultValue); */

#define METHOD_VOID(CN, Mth, ...)                   \
    void CN##_##Mth(                           \
        RFC_PARAMS(CN##Class * _this, __VA_ARGS__))
/* First body statement MUST be: ASSEST_Void(_this); */

//------------------------------------------------------------------------------
/**
 * METHOD_VOID_LIFECYCLE -- for _Prepare, _Run, _Stop, _Fail, _Destroy.
 * Uses ASSEST_Lifecycle_Void (integrity-only check) instead of ASSEST_Void,
 * allowing the method to execute when appStatus is not yet CLASS_RUNNING.
 */
#define METHOD_VOID_LIFECYCLE(CN, Mth, ...)         \
    void CN##_##Mth(                           \
        RFC_PARAMS(CN##Class * _this, __VA_ARGS__))
/* First body statement MUST be: ASSEST_Lifecycle_Void(_this);    */
/* Use for: _Prepare, _Run, _Stop, _Fail, _Destroy.               */

#define METHOD_CREATE(CN, ...)                      \
    CN##Class *                                     \
    RFC_CREATE_FN(CN)(                              \
        RFC_PARAMS(CN##Class * _this, __VA_ARGS__))
/* First body statements MUST be: ASSEST_Value(_this, NULL);      */
/*                                INIT_CLASS(CN);                  */

/*===========================================================================
 * Section 8 -- Instantiation Macros
 *=========================================================================*/

/* CALL_CREATE -- static allocation with build-level suffix */
#define CALL_CREATE(Cls, ...)  \
    RFC_CREATE_FN(Cls)(__VA_ARGS__)

/* CALL_CREATE_ALLOC -- heap allocation; result MUST be checked against NULL */
#define CALL_CREATE_ALLOC(Cls, ...)        \
    ((Cls##Class *) RFC_MarkDynamic(       \
        RFC_CREATE_FN(Cls)(                \
            (Cls##Class *)                 \
            MALLOC_CLASS(sizeof(Cls##Class)),\
            ##__VA_ARGS__)))

/*===========================================================================
 * Section 8.1 -- Polymorphism (optional virtual dispatch)
 * A class MAY support runtime polymorphism by declaring, as the field
 * immediately after ExecManagerClass base, a const vtable pointer:
 *     const struct <Class>Dispatch * dispatch;
 * <Class>Dispatch is a struct of function pointers, each taking the
 * instance as first argument. A concrete backend provides a const
 * dispatch table; _Create binds it (validate with ASSEST_ArgPtr).
 * Public virtual methods run their ASSEST guard, then dispatch via
 * CALL_VIRTUAL. Each dispatch target is itself an internal METHOD with
 * its own ASSEST guard (Section 7).
 *=========================================================================*/

/* CALL_VIRTUAL -- dispatch a virtual call through the instance vtable */
#define CALL_VIRTUAL(_this, method, ...) \
    ((_this)->dispatch->method(RFC_PARAMS((_this), __VA_ARGS__)))

/*===========================================================================
 * ExecManagerClass lifecycle prototypes and LinuxTimeStamp() are declared in
 * ExecManagerClass.h (isolated); implementations reside in ExecManagerClass.c.
 *=========================================================================*/

__EXTERN_C_END

#endif /* RFC_OOP_C_H */
