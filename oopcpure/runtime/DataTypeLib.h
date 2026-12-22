//------------------------------------------------------------------------------
/**
 * @file    DataTypeLib.h
 * @brief   OOPCpure base type & macro library: cross-platform data types,
 *          cross-compilation linkage, value/pointer cast macros, bitmask tokens.
 *          Base library of the OOPCpure framework (supersedes OOPCBaseLib.h).
 * @author  Celso de Oliveira <celso.olvra@oopcpure.com>
 * @version 1
 *
 * SPDX-License-Identifier: Zlib
 * Copyright (c) 2026 OOPCpure Laboratories Inc.
 *
 * @par Origin / Authorship
 * Derived from the DataTypeLib of the VNDBS metaheuristic (Celso de Oliveira,
 * M.Sc. dissertation, UFMG, 2012). Promoted to the OOPCpure base library and
 * extended with an OOPCpure compatibility layer (lowercase R3 cast-macro aliases
 * and control-character constants) -- see the "OOPCpure compatibility" block below.
 */
#ifndef DataTypeLibH
#define DataTypeLibH

#include <stdint.h>
#include <stddef.h>   /* NULL, size_t, ptrdiff_t - freestanding header */
#include <stdbool.h>
#include <stdalign.h>
#include <limits.h>   /* ULONG_MAX/CHAR_BIT - freestanding header */

#if defined(_MSC_VER)
    /* Ambiente Visual Studio (MSVC) */
#include <vadefs.h>

#elif defined(__arm__) || defined(__aarch64__) || defined(_M_ARM) || defined(_M_ARM64)
    /* ARM Environment (ARM Compiler, Keil, GCC/Clang for ARM) */
    #include <stdint.h>
    /* NB: <_types.h>/<cdefs.h> intentionally NOT included -- they are
       BSD/Darwin-only (hosted ARM) and are absent on bare-metal Cortex-M,
       which broke the freestanding build. <stdint.h> above is sufficient. */
#else
    /* Other compilers / C99: nothing toolchain-specific is required here --
       <stdint.h> is already included unconditionally above. This branch used
       to include <_stdint.h>, which is not a standard header on any toolchain
       and broke every generic GCC/Clang (non-ARM) host build. */
#endif


#ifndef _ERRNO_T_DEFINED
    typedef int        __errno_t;  /* OOPCPURE-DEVIATE: Rule 19 -- mirrors errno_t of C11 Annex K, which is int */
    typedef __errno_t errno_t;
    #define _ERRNO_T_DEFINED
#endif

#ifndef __STDINT_EXP
    #if defined(__GNUC__) 
        #if (__GNUC__ > 3 || (__GNUC__ == 3 && __GNUC_MINOR__ >= 2))
        /* gcc > 3.2 implicitly defines the values we are interested */
            #define __STDINT_EXP(x) __##x##__
        #else
            #define __STDINT_EXP(x) x
            #include <limits.h>
        #endif
    #else
        #define __STDINT_EXP(x) x
        #include <limits.h>
    #endif
#endif

#ifndef SIZE_MAX
/* This must match size_t in stddef.h, currently long unsigned int */
    #ifdef __SIZE_MAX__
        #define SIZE_MAX (__SIZE_MAX__)
    #else
        #define SIZE_MAX (__STDINT_EXP(LONG_MAX) * 2UL + 1)
    #endif
#endif

#ifndef RSIZE_MAX
    #define RSIZE_MAX SIZE_MAX
#endif

#ifndef CHECK_RSIZE
    #if RSIZE_MAX == SIZE_MAX
        #define CHECK_RSIZE(s) 0
    #else
        #define CHECK_RSIZE(s) (RSIZE_MAX == SIZE_MAX ? 0 : (s) > RSIZE_MAX)
    #endif
#endif


/* Nonzero if X is not aligned on a "long" boundary.
 * This macro is used to skip a few bytes to find an aligned pointer.
 * It's better to keep it as is even if _HAVE_HW_MISALIGNED_ACCESS is enabled,
 * to avoid small performance penalties (if they are not zero).  */
#ifndef UNALIGNED_X
    #define UNALIGNED_X(X) ((uintptr_t)(X) & (sizeof(unsigned long) - 1))
#endif

/* Nonzero if either X or Y is not aligned on a "long" boundary.  */
#ifndef UNALIGNED_X_Y
    #define UNALIGNED_X_Y(X, Y)                            \
        (((uintptr_t)(X) & (sizeof(unsigned long) - 1))    \
         | ((uintptr_t)(Y) & (sizeof(unsigned long) - 1)))
#endif

/* How many bytes are copied each iteration of the word copy loop.  */
#ifndef LITTLE_BLOCK_SIZE
    #define LITTLE_BLOCK_SIZE (sizeof(unsigned long))
#endif

/* How many bytes are copied each iteration of the 4X unrolled loop.  */
#ifndef BIG_BLOCK_SIZE
    #define BIG_BLOCK_SIZE (sizeof(unsigned long) << 2)
#endif

/* Threshhold for punting to the little block byte copier.  */
#ifndef TOO_SMALL_LITTLE_BLOCK
    #define TOO_SMALL_LITTLE_BLOCK(LEN) ((LEN) < LITTLE_BLOCK_SIZE)
#endif

/* Threshhold for punting to the big block byte copier.  */
#ifndef TOO_SMALL_BIG_BLOCK
    #define TOO_SMALL_BIG_BLOCK(LEN) ((LEN) < BIG_BLOCK_SIZE)
#endif

/* Macros for detecting endchar.  */
#if ULONG_MAX == 4294967295UL
    #define DETECT_NULL(X) (((X) - 0x01010101UL) & ~(X) & 0x80808080UL)
#elif ULONG_MAX == 18446744073709551615UL
/* Nonzero if X (a long int) contains a NULL byte.  */
    #define DETECT_NULL(X) (((X) - 0x0101010101010101UL) & ~(X) & 0x8080808080808080UL)
#else
    #error long int is not a 32bit or 64bit type.
#endif

/* Returns nonzero if (unsigned long)X contains the byte used to fill (unsigned long)MASK.  */
#ifndef DETECT_CHAR
    #define DETECT_CHAR(X, MASK) (DETECT_NULL(X ^ MASK))
#endif


#if defined(__has_builtin)
    #if !__has_builtin(__builtin_expect)
        #define __builtin_expect(cond, exp) (cond)
    #endif
    #if !__has_builtin(__builtin_unreachable)
        #define __builtin_unreachable()
    #endif
#else
    #ifndef __builtin_expect
        #define __builtin_expect(cond, exp) (cond)
    #endif
    #ifndef __builtin_unreachable
        #define __builtin_unreachable()
    #endif
#endif


#ifdef __cplusplus
    #define __EXTERN_C           extern "C" {
    #define __EXTERN_C_END       }
    #define __GLB                ::
#else
    #define __EXTERN_C
    #define __EXTERN_C_END
    #define __GLB
#endif

    /* Enter the safe C-Linkage cross-compilation scope */
__EXTERN_C

/* Memory Alignment Layer */
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
    #define ALIGN_TO(bytes) _Alignas(bytes)
    #define GET_ALIGNMENT_OF(type) _Alignof(type)
#else
    #if defined(__GNUC__) || defined(__clang__)
        #define ALIGN_TO(bytes) __attribute__((aligned(bytes)))
        #define GET_ALIGNMENT_OF(type) __alignof__(type)
    #elif defined(_MSC_VER)
        #define ALIGN_TO(bytes) __declspec(align(bytes))
        #define GET_ALIGNMENT_OF(type) __alignof(type)
    #else
        #define ALIGN_TO(bytes) /**/
        #define GET_ALIGNMENT_OF(type) (sizeof(type))
    #endif
#endif

/* Primitive Fallback Layer */
#if !(defined(INT8_MAX) && defined(UINT8_MAX))
    #define DECLARE_INTXT_TYPE(x,y,z) typedef x y##z##_t;
    #define DECLARE_GENERATE_INTXT_TYPES                            \
                DECLARE_INTXT_TYPE(signed char,int,8)               \
                DECLARE_INTXT_TYPE(unsigned char,uint,8)            \
                DECLARE_INTXT_TYPE(signed short int,int,16) /* OOPCPURE-DEVIATE: Rule 19 -- this header DEFINES the fixed-width types from the native ones */ \
                DECLARE_INTXT_TYPE(unsigned short int,uint,16) /* OOPCPURE-DEVIATE: Rule 19 -- this header DEFINES the fixed-width types from the native ones */ \
                DECLARE_INTXT_TYPE(signed int,int,32)               \
                DECLARE_INTXT_TYPE(unsigned int,uint,32)            \
                DECLARE_INTXT_TYPE(signed long long int,int,64) /* OOPCPURE-DEVIATE: Rule 19 -- this header DEFINES the fixed-width types from the native ones */ \
                DECLARE_INTXT_TYPE(unsigned long long int,uint,64) /* OOPCPURE-DEVIATE: Rule 19 -- this header DEFINES the fixed-width types from the native ones */

    #if defined(__SIZEOF_INT128__)
        #define DECLARE_GENERATE_INT128T_TYPES                      \
                    DECLARE_INTXT_TYPE(__int128, int, 128)              \
                    DECLARE_INTXT_TYPE(unsigned __int128, uint, 128)
    #else
        #define DECLARE_GENERATE_INT128T_TYPES  /**/
    #endif

    #define DECLARE_INTXT_TYPES             \
                DECLARE_GENERATE_INTXT_TYPES    \
                DECLARE_GENERATE_INT128T_TYPES
    
    DECLARE_INTXT_TYPES
#endif
    
/* PascalCase Type Generators */
#define DECLARE_INT_TYPE(x,y,z) typedef x##z##_t y##z;
#define DECLARE_FLOAT_TYPE(x,y,z) typedef x y##z;

#define GENERATE_GENERAL_INT_TYPES  \
    DECLARE_INT_TYPE(int,Int,8)     \
    DECLARE_INT_TYPE(int,Int,16)    \
    DECLARE_INT_TYPE(int,Int,32)    \
    DECLARE_INT_TYPE(int,Int,64)    \
    DECLARE_INT_TYPE(uint,UInt,8)   \
    DECLARE_INT_TYPE(uint,UInt,16)  \
    DECLARE_INT_TYPE(uint,UInt,32)  \
    DECLARE_INT_TYPE(uint,UInt,64)  \
    typedef uintptr_t WordPtr;

#if defined(__SIZEOF_INT128__)
    /* Self-contained: do NOT rely on int128_t/uint128_t (absent when <stdint.h>
     * is present, as it does not define the 128-bit *_t names). */
    #define GENERATE_INT128_TYPE                        \
            typedef __int128 Int128;                    \
            typedef unsigned __int128 UInt128;
#else
    #define GENERATE_INT128_TYPE    /**/
#endif

#define GENERATE_GENERAL_CHAR_TYPES     \
        typedef unsigned char uchar_t;  \
        typedef signed char char_t ;

#define GENERATE_INT_TYPES          \
        GENERATE_GENERAL_INT_TYPES  \
        GENERATE_GENERAL_CHAR_TYPES \
        GENERATE_INT128_TYPE

/* _Float16 availability is decided ONLY by the compiler's own feature macro.
   Architecture is not a valid proxy: __x86_64__/__aarch64__ say nothing about
   _Float16 support -- GCC only gained it on x86-64 in version 12, so gating on
   the architecture made every earlier x86-64 GCC (e.g. MinGW 8.1) fail to
   compile the type and then trip VALIDATE_TYPE_SIZE(Float16, 2). */
#if defined(__FLT16_MANT_DIG__)
    #if defined(__GNUC__) || defined(__clang__)
        #define GENERATE_FLOAT16_TYPE DECLARE_FLOAT_TYPE(_Float16, Float, 16)
    #else
        #define GENERATE_FLOAT16_TYPE /**/
    #endif
#else
    #define GENERATE_FLOAT16_TYPE /**/
#endif

#if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
    #define GENERATE_FLOAT80_TYPE DECLARE_FLOAT_TYPE(long double, Float, 80)
#else
    #define GENERATE_FLOAT80_TYPE /**/
#endif

#if defined(__INTEL_COMPILER)
    #define GENERATE_FLOAT128_TYPE DECLARE_FLOAT_TYPE(_Quad, Float, 128)
#else
    #if defined(__SIZEOF_FLOAT128__)
        #define GENERATE_FLOAT128_TYPE DECLARE_FLOAT_TYPE(__float128, Float, 128)
    #else
        #if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 113)
            #define GENERATE_FLOAT128_TYPE DECLARE_FLOAT_TYPE(long double, Float, 128)
        #else
            #define GENERATE_FLOAT128_TYPE /**/
        #endif
    #endif
#endif

#define GENERATE_FLOAT_TYPES \
    GENERATE_FLOAT16_TYPE \
    DECLARE_FLOAT_TYPE(float,Float,32) \
    DECLARE_FLOAT_TYPE(double,Float,64) \
    GENERATE_FLOAT80_TYPE \
    GENERATE_FLOAT128_TYPE

/* Initialize Architectural Types */
GENERATE_INT_TYPES
GENERATE_FLOAT_TYPES

/* Boolean and Legacy Windows Types */
#if !(defined(__bool_true_false_are_defined) || defined(__cplusplus) || defined(_Bool))
    typedef int bool;  /* OOPCPURE-DEVIATE: Rule 19 -- C89 fallback where <stdbool.h> is absent; C17 takes stdbool */
    #define false 0
    #define true 1
    #define __bool_true_false_are_defined 1
#endif
    typedef bool Bool;

#ifndef DWORD
    #define DWORD           UInt32
#endif
#ifndef WORD
    #define WORD            UInt16
#endif
#ifndef BYTE
    #define BYTE            UInt8
#endif
#ifndef UChar
    #define UChar           uchar_t
#endif

/* Functional Value Casting Layer */
#define __Char(x)    ((char)(x))
#define __UChar(x)   ((UChar)(x))
#define __Int8(x)    ((Int8)(x))
#define __Int16(x)   ((Int16)(x))
#define __Int32(x)   ((Int32)(x))
#define __Int64(x)   ((Int64)(x))
#define __UInt8(x)   ((UInt8)(x))
#define __UInt16(x)  ((UInt16)(x))
#define __UInt32(x)  ((UInt32)(x))
#define __UInt64(x)  ((UInt64)(x))
#define __Float32(x) ((Float32)(x))
#define __Float64(x) ((Float64)(x))
#define __Bool(x)    ((Bool)(x))
#define __bool(x)    ((bool)(x))
#define __DWORD(x)   ((DWORD)(x))
#define __WORD(x)    ((WORD)(x))
#define __BYTE(x)    ((BYTE)(x))

#if defined(__SIZEOF_INT128__)
    #define __Int128(x)    ((Int128)(x))
    #define __int128_t(x)  ((int128_t)(x))
    #define __UInt128(x)   ((UInt128)(x))
    #define __uint128_t(x) ((uint128_t)(x))
#endif

#if defined(__FLT16_MANT_DIG__) || defined(__x86_64__) || defined(__aarch64__)
    #if defined(__GNUC__) || defined(__clang__)
        #define __Float16(x)  ((Float16)(x))
    #endif
#endif
#if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
    #define __Float80(x)  ((Float80)(x))
#endif

#if defined(__SIZEOF_FLOAT128__) || (defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 113))
    #define __Float128(x) ((Float128)(x))
#endif

#define __int8_t(x)   ((int8_t)(x))
#define __int16_t(x)  ((int16_t)(x))
#define __int32_t(x)  ((int32_t)(x))
#define __int64_t(x)  ((int64_t)(x))
#define __uint8_t(x)  ((uint8_t)(x))
#define __uint16_t(x) ((uint16_t)(x))
#define __uint32_t(x) ((uint32_t)(x))
#define __uint64_t(x) ((uint64_t)(x))
#define __float(x)    ((float)(x))
#define __double(x)   ((double)(x))

/* Functional Pointer Casting Layer */
#define __pvoid(x)          ((void*)(x))
#define __PInt8(x)          ((Int8*)(x))
#define __PChar(x)          ((char*)(x))
#define __PUChar(x)         ((uchar_t*)(x))
#define __PInt16(x)         ((Int16*)(x))
#define __PInt32(x)         ((Int32*)(x))
#define __PInt64(x)         ((Int64*)(x))
#define __PUInt8(x)         ((UInt8*)(x))
#define __PUInt16(x)        ((UInt16*)(x))
#define __PUInt32(x)        ((UInt32*)(x))
#define __PUInt64(x)        ((UInt64*)(x))
#define __PFloat32(x)       ((Float32*)(x))
#define __PFloat64(x)       ((Float64*)(x))

//------------------------------------------------------------------------------
/* === OOPCpure compatibility (OOPCpure base-library role) ===================
 * Aliases the OOPCpure R3 lowercase cast-macro family and the control-character
 * constants onto this library's canonical casts, so RFC_OOP_C.h and the
 * converted classes compile unchanged now that DataTypeLib.h supersedes
 * OOPCBaseLib.h. (NULL and bool come from <stddef.h>/<stdbool.h> above.)
 * ========================================================================== */
#define __uint8(x)          __UInt8(x)
#define __uint32(x)         __UInt32(x)
#define __uint64(x)         __UInt64(x)
#define __puint8(x)         __PUInt8(x)
#define LINE_FEED           __uint8(0x0A)
#define CARRIAGE_RETURN     __uint8(0x0D)
#define __PBool(x)          ((Bool*)(x))
#define __Pbool(x)          ((bool*)(x))
#define __PDWORD(x)         ((DWORD*)(x))
#define __PWORD(x)          ((WORD*)(x))
#define __PBYTE(x)          ((BYTE*)(x))

#if defined(__SIZEOF_INT128__)
    #define __PInt128(x)    ((Int128*)(x))
    #define __PUInt128(x)   ((UInt128*)(x))
#endif

#if defined(__FLT16_MANT_DIG__) || defined(__x86_64__) || defined(__aarch64__)
    #if defined(__GNUC__) || defined(__clang__)
        #define __PFloat16(x)   ((Float16*)(x))
    #endif
#endif

#if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
    #define __PFloat80(x)   ((Float80*)(x))
#endif

#if defined(__SIZEOF_FLOAT128__) || (defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 113))
    #define __PFloat128(x)  ((Float128*)(x))
#endif

#define __pint8_t(x)        ((int8_t*)(x))
#define __pint16_t(x)       ((int16_t*)(x))
#define __pint32_t(x)       ((int32_t*)(x))
#define __pint64_t(x)       ((int64_t*)(x))
#define __puint8_t(x)      ((uint8_t*)(x))
#define __puint16_t(x)     ((uint16_t*)(x))
#define __puint32_t(x)     ((uint32_t*)(x))
#define __puint64_t(x)     ((uint64_t*)(x))
#define __pfloat(x)         ((float*)(x))
#define __pdouble(x)        ((double*)(x))
#define __plong_double(x)   ((long double*)(x))

/* Content Pointer Dereferencing Architecture */
#define     __CInt8(x)      (*__PInt8(x))
#define     __CUInt8(x)     (*__PUInt8(x))
#define     __CInt16(x)     (*__PInt16(x))
#define     __CUInt16(x)    (*__PUInt16(x))
#define     __CInt32(x)     (*__PInt32(x))
#define     __CUInt32(x)    (*__PUInt32(x))
#define     __CInt64(x)     (*__PInt64(x))
#define     __CUInt64(x)    (*__PUInt64(x))
#define     __CFloat32(x)   (*__PFloat32(x))
#define     __CFloat64(x)   (*__PFloat64(x))
#define     __CBool(x)      (*__PBool(x))
#define     __Cbool(x)      (*__Pbool(x))
#define     __CDWORD(x)     (*__PDWORD(x))
#define     __CWORD(x)      (*__PWORD(x))
#define     __CBYTE(x)      (*__PBYTE(x))

#if defined(__SIZEOF_INT128__)
    #define __CInt128(x)    (*__PInt128(x))
    #define __CUInt128(x)   (*__PUInt128(x))
#endif
#if defined(__FLT16_MANT_DIG__) || defined(__x86_64__) || defined(__aarch64__)
    #if defined(__GNUC__) || defined(__clang__)
        #define __CFloat16(x)   (*__PFloat16(x))
    #endif
#endif
#if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
    #define __CFloat80(x)   (*__PFloat80(x))
#endif
#if defined(__SIZEOF_FLOAT128__) || (defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 113))
    #define __CFloat128(x)  (*__PFloat128(x))
#endif

/* Compile-Time Size Audit Layer */
#ifdef __cplusplus
    #define VALIDATE_TYPE_SIZE(type, expected_bytes) static_assert(sizeof(type) == (size_t)(expected_bytes), "Binary validation fault!")
#else
    #if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
        #define VALIDATE_TYPE_SIZE(type, expected_bytes) _Static_assert(sizeof(type) == (size_t)(expected_bytes), "Binary validation fault!")
    #else
        #define VALIDATE_TYPE_SIZE(type, expected_bytes) typedef char validation_fault_##type[(sizeof(type) == (size_t)(expected_bytes)) ? 1 : -1]
    #endif
#endif

VALIDATE_TYPE_SIZE(Int8, 1);
VALIDATE_TYPE_SIZE(Int16, 2);
VALIDATE_TYPE_SIZE(Int32, 4);
VALIDATE_TYPE_SIZE(Int64, 8);
VALIDATE_TYPE_SIZE(UInt8, 1);
VALIDATE_TYPE_SIZE(UInt16, 2);
VALIDATE_TYPE_SIZE(UInt32, 4);
VALIDATE_TYPE_SIZE(UInt64, 8);
VALIDATE_TYPE_SIZE(Float32, 4);
VALIDATE_TYPE_SIZE(Float64, 8);

/* Guard MUST mirror GENERATE_FLOAT16_TYPE exactly, or the assert fires on a
   type that was never generated. */
#if defined(__FLT16_MANT_DIG__)
    #if defined(__GNUC__) || defined(__clang__)
    /* Asserts compile-time execution metrics ensuring Float16 utilizes exactly 2 bytes */
    VALIDATE_TYPE_SIZE(Float16, 2);
    #endif
#endif

/* Hardware Bitmask Macros Generation (Bits 00 to 31) */
#ifndef BIT00
#define BIT00 __UInt8(1)
#endif
#ifndef BIT01
#define BIT01 __UInt8(__UInt8(BIT00)<<1L)
#endif
#ifndef BIT02
#define BIT02 __UInt8(__UInt8(BIT01)<<1L)
#endif
#ifndef BIT03
#define BIT03 __UInt8(__UInt8(BIT02)<<1L)
#endif
#ifndef BIT04
#define BIT04 __UInt8(__UInt8(BIT03)<<1L)
#endif
#ifndef BIT05
#define BIT05 __UInt8(__UInt8(BIT04)<<1L)
#endif
#ifndef BIT06
#define BIT06 __UInt8(__UInt8(BIT05)<<1L)
#endif
#ifndef BIT07
#define BIT07 __UInt8(__UInt8(BIT06)<<1L)
#endif
#ifndef BIT08
#define BIT08 __UInt16(__UInt16(BIT07)<<1L)
#endif
#ifndef BIT09
#define BIT09 __UInt16(__UInt16(BIT08)<<1L)
#endif
#ifndef BIT10
#define BIT10 __UInt16(__UInt16(BIT09)<<1L)
#endif
#ifndef BIT11
#define BIT11 __UInt16(__UInt16(BIT10)<<1L)
#endif
#ifndef BIT12
#define BIT12 __UInt16(__UInt16(BIT11)<<1L)
#endif
#ifndef BIT13
#define BIT13 __UInt16(__UInt16(BIT12)<<1L)
#endif
#ifndef BIT14
#define BIT14 __UInt16(__UInt16(BIT13)<<1L)
#endif
#ifndef BIT15
#define BIT15 __UInt16(__UInt16(BIT14)<<1L)
#endif
#ifndef BIT16
#define BIT16 __UInt32(__UInt32(BIT15)<<1L)
#endif
#ifndef BIT17
#define BIT17 __UInt32(__UInt32(BIT16)<<1L)
#endif
#ifndef BIT18
#define BIT18 __UInt32(__UInt32(BIT17)<<1L)
#endif
#ifndef BIT19
#define BIT19 __UInt32(__UInt32(BIT18)<<1L)
#endif
#ifndef BIT20
#define BIT20 __UInt32(__UInt32(BIT19)<<1L)
#endif
#ifndef BIT21
#define BIT21 __UInt32(__UInt32(BIT20)<<1L)
#endif
#ifndef BIT22
#define BIT22 __UInt32(__UInt32(BIT21)<<1L)
#endif
#ifndef BIT23
#define BIT23 __UInt32(__UInt32(BIT22)<<1L)
#endif
#ifndef BIT24
#define BIT24 __UInt32(__UInt32(BIT23)<<1L)
#endif
#ifndef BIT25
#define BIT25 __UInt32(__UInt32(BIT24)<<1L)
#endif
#ifndef BIT26
#define BIT26 __UInt32(__UInt32(BIT25)<<1L)
#endif
#ifndef BIT27
#define BIT27 __UInt32(__UInt32(BIT26)<<1L)
#endif
#ifndef BIT28
#define BIT28 __UInt32(__UInt32(BIT27)<<1L)
#endif
#ifndef BIT29
#define BIT29 __UInt32(__UInt32(BIT28)<<1L)
#endif
#ifndef BIT30
#define BIT30 __UInt32(__UInt32(BIT29)<<1L)
#endif
#ifndef BIT31
#define BIT31 __UInt32(__UInt32(BIT30)<<1L)
#endif

/* Hardware Bitmask Macros Generation (Bits 32 to 63) */
#define __V_64BIT(x) __UInt64(x)
#ifndef BIT32
#define BIT32 __V_64BIT(__V_64BIT(BIT31)<<1L)
#endif
#ifndef BIT33
#define BIT33 __V_64BIT(__V_64BIT(BIT32)<<1L)
#endif
#ifndef BIT34
#define BIT34 __V_64BIT(__V_64BIT(BIT33)<<1L)
#endif
#ifndef BIT35
#define BIT35 __V_64BIT(__V_64BIT(BIT34)<<1L)
#endif
#ifndef BIT36
#define BIT36 __V_64BIT(__V_64BIT(BIT35)<<1L)
#endif
#ifndef BIT37
#define BIT37 __V_64BIT(__V_64BIT(BIT36)<<1L)
#endif
#ifndef BIT38
#define BIT38 __V_64BIT(__V_64BIT(BIT37)<<1L)
#endif
#ifndef BIT39
#define BIT39 __V_64BIT(__V_64BIT(BIT38)<<1L)
#endif
#ifndef BIT40
#define BIT40 __V_64BIT(__V_64BIT(BIT39)<<1L)
#endif
#ifndef BIT41
#define BIT41 __V_64BIT(__V_64BIT(BIT40)<<1L)
#endif
#ifndef BIT42
#define BIT42 __V_64BIT(__V_64BIT(BIT41)<<1L)
#endif
#ifndef BIT43
#define BIT43 __V_64BIT(__V_64BIT(BIT42)<<1L)
#endif
#ifndef BIT44
#define BIT44 __V_64BIT(__V_64BIT(BIT43)<<1L)
#endif
#ifndef BIT45
#define BIT45 __V_64BIT(__V_64BIT(BIT44)<<1L)
#endif
#ifndef BIT46
#define BIT46 __V_64BIT(__V_64BIT(BIT45)<<1L)
#endif
#ifndef BIT47
#define BIT47 __V_64BIT(__V_64BIT(BIT46)<<1L)
#endif
#ifndef BIT48
#define BIT48 __V_64BIT(__V_64BIT(BIT47)<<1L)
#endif
#ifndef BIT49
#define BIT49 __V_64BIT(__V_64BIT(BIT48)<<1L)
#endif
#ifndef BIT50
#define BIT50 __V_64BIT(__V_64BIT(BIT49)<<1L)
#endif
#ifndef BIT51
#define BIT51 __V_64BIT(__V_64BIT(BIT50)<<1L)
#endif
#ifndef BIT52
#define BIT52 __V_64BIT(__V_64BIT(BIT51)<<1L)
#endif
#ifndef BIT53
#define BIT53 __V_64BIT(__V_64BIT(BIT52)<<1L)
#endif
#ifndef BIT54
#define BIT54 __V_64BIT(__V_64BIT(BIT53)<<1L)
#endif
#ifndef BIT55
#define BIT55 __V_64BIT(__V_64BIT(BIT54)<<1L)
#endif
#ifndef BIT56
#define BIT56 __V_64BIT(__V_64BIT(BIT55)<<1L)
#endif
#ifndef BIT57
#define BIT57 __V_64BIT(__V_64BIT(BIT56)<<1L)
#endif
#ifndef BIT58
#define BIT58 __V_64BIT(__V_64BIT(BIT57)<<1L)
#endif
#ifndef BIT59
#define BIT59 __V_64BIT(__V_64BIT(BIT58)<<1L)
#endif
#ifndef BIT60
#define BIT60 __V_64BIT(__V_64BIT(BIT59)<<1L)
#endif
#ifndef BIT61
#define BIT61 __V_64BIT(__V_64BIT(BIT60)<<1L)
#endif
#ifndef BIT62
#define BIT62 __V_64BIT(__V_64BIT(BIT61)<<1L)
#endif
#ifndef BIT63
#define BIT63 __V_64BIT(__V_64BIT(BIT62)<<1L)
#endif

/* Hexadecimal Bit Aliases Mappings */
#ifndef BIT00H
#define BIT00H BIT00
#endif
#ifndef BIT01H
#define BIT01H BIT01
#endif
#ifndef BIT02H
#define BIT02H BIT02
#endif
#ifndef BIT03H
#define BIT03H BIT03
#endif
#ifndef BIT04H
#define BIT04H BIT04
#endif
#ifndef BIT05H
#define BIT05H BIT05
#endif
#ifndef BIT06H
#define BIT06H BIT06
#endif
#ifndef BIT07H
#define BIT07H BIT07
#endif
#ifndef BIT08H
#define BIT08H BIT08
#endif
#ifndef BIT09H
#define BIT09H BIT09
#endif
#ifndef BIT0AH
#define BIT0AH BIT10
#endif
#ifndef BIT0BH
#define BIT0BH BIT11
#endif
#ifndef BIT0CH
#define BIT0CH BIT12
#endif
#ifndef BIT0DH
#define BIT0DH BIT13
#endif
#ifndef BIT0EH
#define BIT0EH BIT14
#endif
#ifndef BIT0FH
#define BIT0FH BIT15
#endif
#ifndef BIT10H
#define BIT10H BIT16
#endif
#ifndef BIT11H
#define BIT11H BIT17
#endif
#ifndef BIT12H
#define BIT12H BIT18
#endif
#ifndef BIT13H
#define BIT13H BIT19
#endif
#ifndef BIT14H
#define BIT14H BIT20
#endif
#ifndef BIT15H
#define BIT15H BIT21
#endif
#ifndef BIT16H
#define BIT16H BIT22
#endif
#ifndef BIT17H
#define BIT17H BIT23
#endif
#ifndef BIT18H
#define BIT18H BIT24
#endif
#ifndef BIT19H
#define BIT19H BIT25
#endif
#ifndef BIT1AH
#define BIT1AH BIT26
#endif
#ifndef BIT1BH
#define BIT1BH BIT27
#endif
#ifndef BIT1CH
#define BIT1CH BIT28
#endif
#ifndef BIT1DH
#define BIT1DH BIT29
#endif
#ifndef BIT1EH
#define BIT1EH BIT30
#endif
#ifndef BIT1FH
#define BIT1FH BIT31
#endif
#ifndef BIT20H
#define BIT20H BIT32
#endif 
#ifndef BIT21H
#define BIT21H BIT33
#endif 
#ifndef BIT22H
#define BIT22H BIT34
#endif 
#ifndef BIT23H
#define BIT23H BIT35
#endif 
#ifndef BIT24H
#define BIT24H BIT36
#endif 
#ifndef BIT25H
#define BIT25H BIT37
#endif 
#ifndef BIT26H
#define BIT26H BIT38
#endif 
#ifndef BIT27H
#define BIT27H BIT39
#endif 
#ifndef BIT28H
#define BIT28H BIT40
#endif 
#ifndef BIT29H
#define BIT29H BIT41
#endif 
#ifndef BIT2AH
#define BIT2AH BIT42
#endif 
#ifndef BIT2BH
#define BIT2BH BIT43
#endif 
#ifndef BIT2CH
#define BIT2CH BIT44
#endif 
#ifndef BIT2DH
#define BIT2DH BIT45
#endif 
#ifndef BIT2EH
#define BIT2EH BIT46
#endif 
#ifndef BIT2FH
#define BIT2FH BIT47
#endif 
#ifndef BIT30H
#define BIT30H BIT48
#endif 
#ifndef BIT31H
#define BIT31H BIT49
#endif 
#ifndef BIT32H
#define BIT32H BIT50
#endif 
#ifndef BIT33H
#define BIT33H BIT51
#endif 
#ifndef BIT34H
#define BIT34H BIT52
#endif 
#ifndef BIT35H
#define BIT35H BIT53
#endif 
#ifndef BIT36H
#define BIT36H BIT54
#endif 
#ifndef BIT37H
#define BIT37H BIT55
#endif 
#ifndef BIT38H
#define BIT38H BIT56
#endif 
#ifndef BIT39H
#define BIT39H BIT57
#endif 
#ifndef BIT3AH
#define BIT3AH BIT58
#endif 
#ifndef BIT3BH
#define BIT3BH BIT59
#endif 
#ifndef BIT3CH
#define BIT3CH BIT60
#endif 
#ifndef BIT3DH
#define BIT3DH BIT61
#endif 
#ifndef BIT3EH
#define BIT3EH BIT62
#endif 
#ifndef BIT3FH
#define BIT3FH BIT63
#endif

/* Short Form Bit Mappings */
#ifndef BIT0H
#define BIT0H BIT00
#endif
#ifndef BIT1H
#define BIT1H BIT01
#endif
#ifndef BIT2H
#define BIT2H BIT02
#endif
#ifndef BIT3H
#define BIT3H BIT03
#endif
#ifndef BIT4H
#define BIT4H BIT04
#endif
#ifndef BIT5H
#define BIT5H BIT05
#endif
#ifndef BIT6H
#define BIT6H BIT06
#endif
#ifndef BIT7H
#define BIT7H BIT07
#endif
#ifndef BIT8H
#define BIT8H BIT08
#endif
#ifndef BIT9H
#define BIT9H BIT09
#endif
#ifndef BITAH
#define BITAH BIT10
#endif
#ifndef BITBH
#define BITBH BIT11
#endif
#ifndef BITCH
#define BITCH BIT12
#endif
#ifndef BITDH
#define BITDH BIT13
#endif
#ifndef BITEH
#define BITEH BIT14
#endif
#ifndef BITFH
#define BITFH BIT15
#endif

#ifndef BIT0
#define BIT0 BIT00
#endif
#ifndef BIT1
#define BIT1 BIT01
#endif
#ifndef BIT2
#define BIT2 BIT02
#endif
#ifndef BIT3
#define BIT3 BIT03
#endif
#ifndef BIT4
#define BIT4 BIT04
#endif
#ifndef BIT5
#define BIT5 BIT05
#endif
#ifndef BIT6
#define BIT6 BIT06
#endif
#ifndef BIT7
#define BIT7 BIT07
#endif
#ifndef BIT8
#define BIT8 BIT08
#endif
#ifndef BIT9
#define BIT9 BIT09
#endif

/* Type Tokenization Layer via Bitmasking */
#define __S00   (0 << 4)
#define __S01   (1 << 4)
#define __S02   (2 << 4)
#define __S03   (3 << 4)
#define __S04   (4 << 4)
#define __S05   (5 << 4)
#define __S06   (6 << 4)
#define __S07   (7 << 4)
#define __S08   (8 << 4)
#define __S09   (9 << 4)
#define __S10   (10 << 4)
#define __S11   (11 << 4)
#define __S12   (12 << 4)
#define __S13   (13 << 4)
#define __S14   (14 << 4)
#define __S15   (15 << 4)

#define __B_INT     BIT00
#define __B_FLT     BIT01
#define __B_PTR     BIT02
#define __B_USR     BIT03

#define  __TGen         __UInt8(0)
#define  __TPtr         __UInt8(__B_PTR)

#define  __TInt8        __UInt8(__B_INT | __S00)
#define  __TInt16       __UInt8(__B_INT | __S01)
#define  __TInt32       __UInt8(__B_INT | __S02)
#define  __TInt64       __UInt8(__B_INT | __S03)
#if defined(__SIZEOF_INT128__)
    #define __TInt128   __UInt8(__B_INT | __S04)
#endif

#define  __TUInt8       __UInt8(__B_INT | __S05)
#define  __TUInt16      __UInt8(__B_INT | __S06)
#define  __TUInt32      __UInt8(__B_INT | __S07)
#define  __TUInt64      __UInt8(__B_INT | __S08)
#if defined(__SIZEOF_INT128__)
    #define __TUInt128  __UInt8(__B_INT | __S09)
#endif

#if defined(__FLT16_MANT_DIG__) || defined(__x86_64__) || defined(__aarch64__)
    #if defined(__GNUC__) || defined(__clang__)
        #define __TFloat16  __UInt8(__B_FLT | __S00)
    #endif
#endif
#define  __TFloat32     __UInt8(__B_FLT | __S01)
#define  __TFloat64     __UInt8(__B_FLT | __S02)
#if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
    #define __TFloat80  __UInt8(__B_FLT | __S03)
#endif
#if defined(__SIZEOF_FLOAT128__) || (defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 113))
    #define __TFloat128 __UInt8(__B_FLT | __S04)
#endif

#define  __TBool        __UInt8(__B_INT | __B_USR | __S00)
#define  __TBYTE        __UInt8(__B_INT | __B_USR | __S01)
#define  __TWORD        __UInt8(__B_INT | __B_USR | __S02)
#define  __TDWORD       __UInt8(__B_INT | __B_USR | __S03)

#define  __TpInt8       __UInt8(__TInt8   | __B_PTR)
#define  __TpInt16      __UInt8(__TInt16  | __B_PTR)
#define  __TpInt32      __UInt8(__TInt32  | __B_PTR)
#define  __TpInt64      __UInt8(__TInt64  | __B_PTR)
#define  __TpUInt8      __UInt8(__TUInt8  | __B_PTR)
#define  __TpUInt16     __UInt8(__TUInt16 | __B_PTR)
#define  __TpUInt32     __UInt8(__TUInt32 | __B_PTR)
#define  __TpUInt64     __UInt8(__TUInt64 | __B_PTR)
#if defined(__SIZEOF_INT128__)
    #define __TpInt128  __UInt8(__TInt128 | __B_PTR)
    #define __TpUInt128 __UInt8(__TUInt128| __B_PTR)
#endif

#if defined(__FLT16_MANT_DIG__) || defined(__x86_64__) || defined(__aarch64__)
    #if defined(__GNUC__) || defined(__clang__)
        #define __TpFloat16 __UInt8(__TFloat16 | __B_PTR)
    #endif
#endif
#define  __TpFloat32    __UInt8(__TFloat32 | __B_PTR)
#define  __TpFloat64    __UInt8(__TFloat64 | __B_PTR)

#if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
    #define __TpFloat80 __UInt8(__TFloat80 | __B_PTR)
#endif

#if defined(__SIZEOF_FLOAT128__) || (defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 113))
    #define __TpFloat128 __UInt8(__TFloat128 | __B_PTR)
#endif

#define  __TpBool       __UInt8(__TBool   | __B_PTR)
#define  __TpBYTE       __UInt8(__TBYTE   | __B_PTR)
#define  __TpWORD       __UInt8(__TWORD   | __B_PTR)
#define  __TpDWORD      __UInt8(__TDWORD  | __B_PTR)

//------------------------------------------------------------------------------
/**
 * @defgroup TypeInspectionGroup Type Introspection Framework
 * @brief Inline logical predicates for analyzing structural token properties.
 * @{
 */

//------------------------------------------------------------------------------
    /** @brief Evaluates true if the target type token represents a registered Pointer reference. */
#define __IsPointer(token)  ((__UInt8(token) & __B_PTR) != 0)

//------------------------------------------------------------------------------
/** @brief Evaluates true if the target type token maps down to a fundamental Integer primitive. */
#define __IsInteger(token)  ((__UInt8(token) & __B_INT) != 0)

//------------------------------------------------------------------------------
/** @brief Evaluates true if the target type token maps down to a Floating-Point representation. */
#define __IsFloat(token)    ((__UInt8(token) & __B_FLT) != 0)

//------------------------------------------------------------------------------
/** @brief Evaluates true if the target type token describes a custom User-Defined abstract type. */
#define __IsUserType(token) ((__UInt8(token) & __B_USR) != 0)

//------------------------------------------------------------------------------
/** @} */ /* End of TypeInspectionGroup */

//------------------------------------------------------------------------------
/**
 * @defgroup EndianSwapGroup High-Performance Endianness Swapping Layer
 * @brief Low-level bit-reversal architecture utilities for network and protocol parsing.
 * @{
 */

#if defined(__GNUC__) || defined(__clang__)
    #define __Swap16(x) __builtin_bswap16(__UInt16(x))
    #define __Swap32(x) __builtin_bswap32(__UInt32(x))
    #define __Swap64(x) __builtin_bswap64(__UInt64(x))
#elif defined(_MSC_VER)
    #include <intrin.h>   /* compiler intrinsics (no CRT runtime dependency) */ /* OOPCPURE-DEVIATE: MISRA-20.1 -- MSVC-only branch (record D-06) */
    #define __Swap16(x) _byteswap_ushort(__UInt16(x))
    #define __Swap32(x) _byteswap_ulong(__UInt32(x))
    #define __Swap64(x) _byteswap_uint64(__UInt64(x))
#else
    //--------------------------------------------------------------------------
    /** @brief Software-emulated 16-bit endianness byteswap fallback profile. */
    #define __Swap16(x) (__UInt16((__UInt16(x) >> 8) | (__UInt16(x) << 8)))

//------------------------------------------------------------------------------
/** @brief Software-emulated 32-bit endianness byteswap fallback profile. */
    #define __Swap32(x) (__UInt32((__UInt32(x) << 24) | ((__UInt32(x) << 8) & 0x00FF0000) | \
                                     ((__UInt32(x) >> 8) & 0x0000FF00) | (__UInt32(x) >> 24)))

    //--------------------------------------------------------------------------
    /** @brief Software-emulated 64-bit endianness byteswap fallback profile. */
    #define __Swap64(x) (__UInt64(((Int64)__Swap32(__UInt32(x))) << 32) | __Swap32(__UInt32(__UInt64(x) >> 32)))
#endif

//------------------------------------------------------------------------------
/** @} */ /* End of EndianSwapGroup */

//------------------------------------------------------------------------------
/**
 * @defgroup CompilerUtilityGroup Hardware and Compiler Utility Abstraction Layer
 * @brief Portable wrappers for hardware functions, weak symbols, memory operations, and math boundaries.
 * @{
 */

    /*
  ============================================================================
   COMPILER-SPECIFIC WEAK SYMBOL DEFINITION LAYER
  ============================================================================
   Evaluates active compiler fingerprints to inject the correct attribute
   for weak linkage, essential for portable driver override implementations.
 */
#if defined(__CC_ARM) /* Keil uVision 4 */
    #define WEAK __attribute__((weak))
#elif defined(__ICCARM__) /* IAR Ewarm 5.41+ */
    #define WEAK __weak
#elif defined(__GNUC__) /* GCC CS3 2009q3-68 */
    #define WEAK __attribute__((weak))
#else
    #ifndef __weak
        #define __weak __attribute__((weak))
    #endif
    #define WEAK __weak
#endif

    /*
  ============================================================================
   HARDWARE INTERRUPT CONTROL ABSTRACTIONS
  ============================================================================
 */
#ifndef _EINT
    //--------------------------------------------------------------------------
    /**
  * @brief Global interrupt enable macro abstraction mapping.
  */
#define _EINT         __enable_interrupt
#endif

#ifndef _DINT
    //--------------------------------------------------------------------------
    /**
   * @brief Global interrupt disable macro abstraction mapping.
   */
#define _DINT         __disable_interrupt
#endif



/* Close the active C-Linkage block context */
__EXTERN_C_END

//------------------------------------------------------------------------------
/**
 * @defgroup MathUtilityGroup Safe Mathematical Boundary Utilities
 * @brief Thread-safe and side-effect resilient boundary evaluation macros.
 * @{
 */

#undef min   /* OOPCPURE-DEVIATE: MISRA-20.5 -- removes the min macro that platform headers may define (record D-06) */
#undef max   /* OOPCPURE-DEVIATE: MISRA-20.5 -- same, for max (record D-06) */

#ifdef __cplusplus
    #include <algorithm>   /* OOPCPURE-DEVIATE: MISRA-20.1 -- C++-only branch (record D-06) */
    //--------------------------------------------------------------------------
    /**
      * @brief Safe C++11 implementation leveraging standard type-safe boundaries.
      */
    #define min(a, b) (__GLB std::min(a, b))
    #define max(a, b) (__GLB std::max(a, b))
#else
    #if defined(__GNUC__) || defined(__clang__)
    //--------------------------------------------------------------------------
    /**
      * @brief Secure GNU C block-expression statement extension preventing double-evaluation bugs.
      */
        #define min(a,b) \
                    ({ __typeof__ (a) _a = (a); __typeof__ (b) _b = (b); _a < _b ? _a : _b; })

        #define max(a,b) \
                    ({ __typeof__ (a) _a = (a); __typeof__ (b) _b = (b); _a > _b ? _a : _b; })
    #else
    //--------------------------------------------------------------------------
    /**
      * @brief Standard ISO C fallback layout (Warning: Vulnerable to expression side-effects).
      */
        #define min(a, b) (((a) < (b)) ? (a) : (b))
        #define max(a, b) (((a) < (b)) ? (b) : (a))
    #endif
#endif

    //--------------------------------------------------------------------------
    /** @} */ /* End of MathUtilityGroup */
//------------------------------------------------------------------------------
/**
 * @defgroup MemoryUtilityGroup Autonomous Memory Operations Layer
 * @brief Secure header tracking and safe functional routing for memory mutations.
 * @{
 */

//------------------------------------------------------------------------------
/**
 * @brief High-level application alias for memory initialization.
 * @note Routes to the library's own libc-free Setmem primitive (no <string.h>/
 *       memset dependency). Parameter order kept for legacy call-site
 *       compatibility: setmem(dest, length, value).
 */
__EXTERN_C
void * Setmem(void * destMemory, UInt32 lengthMemory, UInt8 tokenValue);
__EXTERN_C_END

    /* Single master (2026-07-20): route setmem -> the library's libc-free Setmem
     * primitive. Every project under projects/ adopts the LibVnd mem/str family
     * (Setmem/Memcpy/Memcmp/Strxxx) directly; libc mem/str appears ONLY in the
     * comparative test/bench oracles (checker allowlist). setmem is a first-class
     * OOPCpure primitive name (used e.g. by ExecManagerClass_Create) and collides
     * with nothing, so it is safe to route here. */
    #define setmem(x,y,z) Setmem((x), (y), (UInt8)(z))

/*
 * NOTE: the standard name `memset` is deliberately NOT #define'd here. Hijacking
 * it globally breaks any translation unit that legitimately pulls <string.h>
 * (e.g. the vendored RT-Thread klibc guarded by RT_KLIBC_USING_LIBC_*), whose
 * `void *memset(void *, int, size_t)` declaration would be macro-mangled. The
 * codebase stays libc-free without it: no project source calls memset by name
 * (enforced by tools/oopc_libc_mem_check.py), and the memset SYMBOL the compiler
 * emits during codegen is provided libc-free by FreestandingCrt.c on no-CRT
 * targets (-DOOPC_PROVIDE_CRT_SYMBOLS), or by the hosted CRT on host builds.
 * Use setmem(dest, len, val) (above) or Setmem() directly in source.
 */

//------------------------------------------------------------------------------
    /** @} */ /* End of MemoryUtilityGroup */

/* C++11 Custom User-Defined Suffix Literals */

#ifdef __cplusplus
    //--------------------------------------------------------------------------
    /**
     * @brief Inlines literal operator extensions to allow expressions like: 12.34_f32
     */
    inline constexpr Float32 operator"" _f32(long double val) { return static_cast<Float32>(val); }
    inline constexpr Float64 operator"" _f64(long double val) { return static_cast<Float64>(val); }

    #if defined(__FLT16_MANT_DIG__) || defined(__x86_64__) || defined(__aarch64__)
        #if defined(__GNUC__) || defined(__clang__)
            inline constexpr Float16 operator"" _f16(long double val) { return static_cast<Float16>(val); }
        #endif
    #endif

    #if defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 64)
        inline constexpr Float80 operator"" _f80(long double val) { return static_cast<Float80>(val); }
    #endif

    #if defined(__SIZEOF_FLOAT128__) || (defined(__LDBL_MANT_DIG__) && (__LDBL_MANT_DIG__ == 113))
    inline constexpr Float128 operator"" _f128(long double val) { return static_cast<Float128>(val); }
    #endif
#endif

//------------------------------------------------------------------------------
/** @} */ /* End of LiteralGroup */

//------------------------------------------------------------------------------
/**
 * \brief Checks if a character is a lowercase letter.
 * \param c The character to be evaluated (ASCII).
 * \return Returns true (non-zero) if 'c' is between 'a' and 'z', 
 * otherwise returns false (zero).
 */
#define IS_LOWER(c) ((c) >= 'a' && (c) <= 'z')

//------------------------------------------------------------------------------
/**
 * \brief Checks if a character is an uppercase letter.
 * \param c The character to be evaluated (ASCII).
 * \return Returns true (non-zero) if 'c' is between 'A' and 'Z', 
 * otherwise returns false (zero).
 */
#define IS_UPPER(c) ((c) >= 'A' && (c) <= 'Z')

//------------------------------------------------------------------------------
/**
 * \brief Checks if a character is a decimal digit ('0'-'9').
 * \param c The character to be evaluated (ASCII).
 * \return Returns true (non-zero) if 'c' is in range ['0', '9'].
 */
#define IS_DECIMAL(c) ((c) >= '0' && (c) <= '9')

//------------------------------------------------------------------------------
/**
 * \brief Checks if a character is a valid hexadecimal digit ('0'-'9', 'a'-'f', 'A'-'F').
 * \param c The character to be evaluated (ASCII).
 * \return Returns true (non-zero) if 'c' is a valid hex digit.
 */
#define IS_HEXA(c) (IS_DECIMAL(c) || ((c) >= 'a' && (c) <= 'f') || ((c) >= 'A' && (c) <= 'F'))

#define RETURN_TYPE_VOID(x)                 ((void*)(x))

//------------------------------------------------------------------------------
/**
 * @defgroup UnalignedAccessGroup Unaligned Word Access Capability
 * @brief Target capability flag + single-instruction unaligned word helpers.
 * @{
 */

//------------------------------------------------------------------------------
/**
 * @brief RFC_UNALIGNED_OK == 1 when the target permits a single word load/store
 *        at an unaligned address (x86/x64, ARMv7-M/ARMv8-M, ...). It is 0 on
 *        strict-alignment cores (ARMv6-M / Cortex-M0/M0+) and unknown setups.
 *        Override explicitly with -DRFC_UNALIGNED_OK=0/1.
 */
#ifndef RFC_UNALIGNED_OK
    #if (defined(__GNUC__) || defined(__clang__) || defined(_MSC_VER)) && \
        (defined(_M_IX86) || defined(_M_X64) || defined(__i386__) || \
         defined(__x86_64__) || defined(__ARM_FEATURE_UNALIGNED))
        #define RFC_UNALIGNED_OK 1
    #else
        #define RFC_UNALIGNED_OK 0
    #endif
#endif

#if RFC_UNALIGNED_OK
    #if defined(__GNUC__) || defined(__clang__)
        /* packed + may_alias => the compiler emits one (possibly unaligned)
           access and no strict-aliasing assumption is made. */
        /* OOPCPURE-DEVIATE: DECLARE-TYPE -- same circularity as RfcW64A4 below, and the same attribute-between-body-and-name shape */
        typedef struct { uintptr_t word; } __attribute__((packed, may_alias)) RfcUWord;
        #define RFC_ULOAD(p)      (((const RfcUWord *)(const void *)(p))->word)
        #define RFC_USTORE(p, x)  (((RfcUWord *)(void *)(p))->word = (uintptr_t)(x))
    #else /* _MSC_VER */
        #define RFC_ULOAD(p)      (*(uintptr_t __unaligned *)(void *)(p))
        #define RFC_USTORE(p, x)  (*(uintptr_t __unaligned *)(void *)(p) = (uintptr_t)(x))
    #endif
#endif

//------------------------------------------------------------------------------
/** @brief `restrict` qualifier (spelling differs across compilers). Lets the
 *         compiler assume no aliasing and batch transfers (e.g. LDM/STM). */
#if defined(__GNUC__) || defined(__clang__)
    #define RFC_RESTRICT __restrict__
#elif defined(_MSC_VER)
    #define RFC_RESTRICT __restrict
#else
    #define RFC_RESTRICT
#endif

//------------------------------------------------------------------------------
/** @brief Load 8 bytes (two 32-bit words) from a >=4-byte-aligned address as a
 *         64-bit value. On ARM (ARMv7-M/ARMv8-M) this lowers to a single LDRD;
 *         used for two-word batched comparison. The address MUST be >= 4-byte
 *         aligned. */
#if defined(__GNUC__) || defined(__clang__)
    /* The type also carries a compiler ATTRIBUTE between body and name, a
       shape the macro form has no place for. */
    /* OOPCPURE-DEVIATE: DECLARE-TYPE -- circular: DECLARE_STRUCT is defined in RFC_OOP_C.h, which includes THIS header before defining it */
    typedef struct { uint64_t word; } __attribute__((aligned(4), may_alias)) RfcW64A4;
    #define RFC_LOAD64A4(p) (((const RfcW64A4 *)(const void *)(p))->word)
#elif defined(_MSC_VER)
    #define RFC_LOAD64A4(p) (*(const unsigned __int64 __unaligned *)(const void *)(p))
#else
    /* Portable fallback: assemble from two 4-byte-aligned halves (no LDRD, but
       correct). Equality compares are endianness-agnostic (both sides assembled
       the same way). */
    #define RFC_LOAD64A4(p) ( (uint64_t)((const uint32_t *)(const void *)(p))[0] | \
                              ((uint64_t)((const uint32_t *)(const void *)(p))[1] << 32) )
#endif

//------------------------------------------------------------------------------
/** @} */ /* End of UnalignedAccessGroup */

#endif /*End of DataTypeLib.h */
