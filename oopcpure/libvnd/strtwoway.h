/* Byte-wise substring search, using the Two-Way algorithm.
 * Copyright (C) 2008, 2010 Eric Blake
 * Permission to use, copy, modify, and distribute this software
 * is freely granted, provided that this notice is preserved.
 */
#define MEMMEM_AVAILABLE(h, h_l, j, n_l)    ((j) <= (h_l) - (n_l))
#define MEM_SHIFT_LENGTH                    256
#define MEMMEM_HASH2(p)                     (((UInt32)(p)[0] - ((UInt32)(p)[-1] << 3)) % sizeof(shift))
#define MEMIMEM_HASH2(pos) \
    ((((uint32_t)CANON_ELEMENT((pos)[0]) << 8) | (uint32_t)CANON_ELEMENT((pos)[-1])) % MEM_SHIFT_LENGTH)


/* Before including this file, you need to include <string.h>, and define:
     RESULT_TYPE_VOID       A macro that expands to the return type.
     MEMMEM_AVAILABLE(h, h_l, j, n_l)   A macro that returns nonzero if there are
                                at least N_L bytes left starting at
                                H[J].  H is 'unsigned char *', H_L, J,
                                and N_L are 'UInt32'; H_L is an
                                lvalue.  For NUL-terminated searches,
                                H_L can be modified each iteration to
                                avoid having to compute the end of H
                                up front.

  For case-insensitivity, you may optionally define:
     CMP_FUNC(p1, p2, l)    A macro that returns 0 iff the first L
                                characters of P1 and P2 are equal.
     CANON_ELEMENT(c)       A macro that canonicalizes an element
                                right after it has been fetched from
                                one of the two strings.  The argument
                                is an 'unsigned char'; the result must
                                be an 'unsigned char' as well.

  This file undefines the macros documented above, and defines
  LONG_NEEDLE_THRESHOLD.
*/

#include <limits.h>
#include <stdint.h>

/* We use the Two-Way string matching algorithm, which guarantees
   linear complexity with constant space.  Additionally, for long
   needles, we also use a bad character shift table similar to the
   Boyer-Moore algorithm to achieve improved (potentially sub-linear)
   performance.

   See http://www-igm.univ-mlv.fr/~lecroq/string/node26.html#SECTION00260
   and http://en.wikipedia.org/wiki/Boyer-Moore_string_search_algorithm
*/

/* Point at which computing a bad-byte shift table is likely to be
   worthwhile.  Small needles should not compute a table, since it
   adds (1 << CHAR_BIT) + NEEDLE_LEN computations of preparation for a
   speedup no greater than a factor of NEEDLE_LEN.  The larger the
   needle, the better the potential performance gain.  On the other
   hand, on non-POSIX systems with CHAR_BIT larger than eight, the
   memory required for the table is prohibitive.  */
#if CHAR_BIT < 10
    #define LONG_NEEDLE_THRESHOLD 32U
#else
    #define LONG_NEEDLE_THRESHOLD SIZE_MAX
#endif

#ifndef MAX
    #define MAX(a, b) ((a < b) ? (b) : (a))
#endif

#ifndef CANON_ELEMENT
#define CANON_ELEMENT(c) c
#endif
#ifndef CMP_FUNC
#define CMP_FUNC memcmp
#endif

/* Perform a critical factorization of NEEDLE, of length NEEDLE_LEN.
   Return the index of the first byte in the right half, and set
   *PERIOD to the global period of the right half.

   The global period of a string is the smallest index (possibly its
   length) at which all remaining bytes in the string are repetitions
   of the prefix (the last repetition may be a subset of the prefix).

   When NEEDLE is factored into two halves, a local period is the
   length of the smallest word that shares a suffix with the left half
   and shares a prefix with the right half.  All factorizations of a
   non-empty NEEDLE have a local period of at least 1 and no greater
   than NEEDLE_LEN.

   A critical factorization has the property that the local period
   equals the global period.  All strings have at least one critical
   factorization with the left half smaller than the global period.

   Given an ordered alphabet, a critical factorization can be computed
   in linear time, with 2 * NEEDLE_LEN comparisons, by computing the
   larger of two ordered maximal suffixes.  The ordered maximal
   suffixes are determined by lexicographic comparison of
   periodicity.  */
static UInt32 critical_factorization(UChar *needleMemory, UInt32 needleMemoryLength, UInt32 *period)
{
    /* Index of last byte of left half, or SIZE_MAX.  */
    UInt32        maxSuffix, maxSuffixReverse;
    UInt32        needleIndexSuffix;    /* Index into NEEDLE for current candidate suffix.  */
    UInt32        curretPeriodOffset;    /* Offset into current period.  */
    UInt32        intermediatePeriod;    /* Intermediate period.  */
    UChar currentByteComparison, testByteComparison; /* Current comparison bytes.  */

    /* Invariants:
       0 <= j < NEEDLE_LEN - 1
       -1 <= maxSuffix{,_rev} < j (treating SIZE_MAX as if it were signed)
       min(maxSuffix, maxSuffixReverse) < global period of NEEDLE
       1 <= p <= global period of NEEDLE
       p == global period of the substring NEEDLE[maxSuffix{,_rev}+1...j]
       1 <= k <= p
    */

    /* Perform lexicographic search.  */
    maxSuffix = (UInt32)-1;
    needleIndexSuffix = 0;
    curretPeriodOffset = intermediatePeriod = 1;
    while (needleIndexSuffix + curretPeriodOffset < needleMemoryLength) 
    {
        currentByteComparison = CANON_ELEMENT(needleMemory[needleIndexSuffix + curretPeriodOffset]);
        testByteComparison = CANON_ELEMENT(needleMemory[(UInt32)(maxSuffix + curretPeriodOffset)]);
        if (currentByteComparison < testByteComparison) 
        {
            /* Suffix is smaller, period is entire prefix so far.  */
            needleIndexSuffix += curretPeriodOffset;
            curretPeriodOffset = 1;
            intermediatePeriod = needleIndexSuffix - maxSuffix;
        }else if (currentByteComparison == testByteComparison) 
        {
            /* Advance through repetition of the current period.  */
            if (curretPeriodOffset != intermediatePeriod)
            {
                ++curretPeriodOffset;
            }else 
            {
                needleIndexSuffix += intermediatePeriod;
                curretPeriodOffset = 1;
            }
        }else /* testByteComparison < currentByteComparison */
        {
            /* Suffix is larger, start over from current location.  */
            maxSuffix = needleIndexSuffix++;
            curretPeriodOffset = intermediatePeriod = 1;
        }
    }
    *period = intermediatePeriod;

    /* Perform reverse lexicographic search.  */
    maxSuffixReverse = (UInt32)-1;
    needleIndexSuffix = 0;
    curretPeriodOffset = intermediatePeriod = 1;
    while (needleIndexSuffix + curretPeriodOffset < needleMemoryLength) 
    {
        currentByteComparison = CANON_ELEMENT(needleMemory[needleIndexSuffix + curretPeriodOffset]);
        testByteComparison = CANON_ELEMENT(needleMemory[maxSuffixReverse + curretPeriodOffset]);
        if (testByteComparison < currentByteComparison) 
        {
            /* Suffix is smaller, period is entire prefix so far.  */
            needleIndexSuffix += curretPeriodOffset;
            curretPeriodOffset = 1;
            intermediatePeriod = needleIndexSuffix - maxSuffixReverse;
        }else if (currentByteComparison == testByteComparison) 
        {
            /* Advance through repetition of the current period.  */
            if (curretPeriodOffset != intermediatePeriod)
            {
                ++curretPeriodOffset;
            }else 
            {
                needleIndexSuffix += intermediatePeriod;
                curretPeriodOffset = 1;
            }
        }else /* currentByteComparison < testByteComparison */
        {
            /* Suffix is larger, start over from current location.  */
            maxSuffixReverse = needleIndexSuffix++;
            curretPeriodOffset = intermediatePeriod = 1;
        }
    }

    /* Choose the longer suffix.  Return the first byte of the right
       half, rather than the last byte of the left half.  */
    if (maxSuffixReverse + 1 < maxSuffix + 1)
    {
        return(maxSuffix + 1);
    }
    
    *period = intermediatePeriod;
    return(maxSuffixReverse + 1);
}

/* Return the first location of non-empty NEEDLE within HAYSTACK, or
   NULL.  HAYSTACK_LEN is the minimum known length of HAYSTACK.  This
   method is optimized for NEEDLE_LEN < LONG_NEEDLE_THRESHOLD.
   Performance is guaranteed to be linear, with an initialization cost
   of 2 * NEEDLE_LEN comparisons.

   If MEMMEM_AVAILABLE does not modify HAYSTACK_LEN (as in memmem), then at
   most 2 * HAYSTACK_LEN - NEEDLE_LEN comparisons occur in searching.
   If MEMMEM_AVAILABLE modifies HAYSTACK_LEN (as in strstr), then at most 3 *
   HAYSTACK_LEN - NEEDLE_LEN comparisons occur in searching.  */
static inline void * two_way_short_needle( UChar *hayStackMemory, UInt32 hayStackMemoryLength,
                                           UChar *needleMemory, UInt32 needleMemoryLength)
{
    UInt32 indexCurrentByteNeedle;      /* Index into current byte of NEEDLE.  */
    UInt32 indexCurrentWindowhayStack;      /* Index into current window of HAYSTACK.  */
    UInt32 periodRightHalfNeedleMemory; /* The period of the right half of needleMemory.  */
    UInt32 indexRightHalfNeedleMemory; /* The index of the right half of needleMemory.  */
    UInt32 memory;

    /* Factor the needleMemory into two halves, such that the left half is
       smaller than the global period, and the right half is
       periodic (with a period as large as NEEDLE_LEN - suffix).  */
    indexRightHalfNeedleMemory = critical_factorization(needleMemory, needleMemoryLength, &periodRightHalfNeedleMemory);

    /* Perform the search.  Each iteration compares the right half
       first.  */
    if (CMP_FUNC(needleMemory, needleMemory + periodRightHalfNeedleMemory, indexRightHalfNeedleMemory) == 0) 
    {
        /* Entire needleMemory is periodic; a mismatch can only advance by the
           period, so use memory to avoid rescanning known occurrences
           of the period.  */
        memory = indexCurrentWindowhayStack = 0;
        
        while (MEMMEM_AVAILABLE(hayStackMemory, hayStackMemoryLength, indexCurrentWindowhayStack, needleMemoryLength)) 
        {
            /* Scan for matches in right half.  */
            indexCurrentByteNeedle = MAX(indexRightHalfNeedleMemory, memory);
            while (indexCurrentByteNeedle < needleMemoryLength && 
                      (CANON_ELEMENT(needleMemory[indexCurrentByteNeedle]) == 
                            CANON_ELEMENT(hayStackMemory[indexCurrentByteNeedle + indexCurrentWindowhayStack])))
            {
                ++indexCurrentByteNeedle;
            }
            if (needleMemoryLength <= indexCurrentByteNeedle) 
            {
                /* Scan for matches in left half.  */
                indexCurrentByteNeedle = indexRightHalfNeedleMemory - 1;
                while (memory < indexCurrentByteNeedle + 1
                       && (CANON_ELEMENT(needleMemory[indexCurrentByteNeedle]) == 
                       CANON_ELEMENT(hayStackMemory[indexCurrentByteNeedle + indexCurrentWindowhayStack])))
               {
                    --indexCurrentByteNeedle;
            }
                
                if (indexCurrentByteNeedle + 1 < memory + 1)
                {
                    return RETURN_TYPE_VOID(hayStackMemory + indexCurrentWindowhayStack);
                }
                /* No match, so remember how many repetitions of period
                   on the right half were scanned.  */
                indexCurrentWindowhayStack += periodRightHalfNeedleMemory;
                memory = needleMemoryLength - periodRightHalfNeedleMemory;
            }else
            {
                indexCurrentWindowhayStack += indexCurrentByteNeedle - indexRightHalfNeedleMemory + 1;
                memory = 0;
            }
        }
    }else 
    {
        /* The two halves of needleMemory are distinct; no extra memory is
           required, and any mismatch results in a maximal shift.  */
        periodRightHalfNeedleMemory = MAX(indexRightHalfNeedleMemory, needleMemoryLength - indexRightHalfNeedleMemory) + 1;
        indexCurrentWindowhayStack = 0;
        while (MEMMEM_AVAILABLE(hayStackMemory, hayStackMemoryLength, indexCurrentWindowhayStack, needleMemoryLength)) 
        {
            /* Scan for matches in right half.  */
            indexCurrentByteNeedle = indexRightHalfNeedleMemory;
            while (indexCurrentByteNeedle < needleMemoryLength && 
                    (CANON_ELEMENT(needleMemory[indexCurrentByteNeedle]) == 
                    CANON_ELEMENT(hayStackMemory[indexCurrentByteNeedle + indexCurrentWindowhayStack])))
            {
                ++indexCurrentByteNeedle;
            }
            
            if (needleMemoryLength <= indexCurrentByteNeedle) 
            {
                /* Scan for matches in left half.  */
                indexCurrentByteNeedle = indexRightHalfNeedleMemory - 1;
                while (indexCurrentByteNeedle != (UInt32)-1
                       && (CANON_ELEMENT(needleMemory[indexCurrentByteNeedle]) == 
                            CANON_ELEMENT(hayStackMemory[indexCurrentByteNeedle + indexCurrentWindowhayStack])))
                {
                    --indexCurrentByteNeedle;
                }
                
                if (indexCurrentByteNeedle == (UInt32)-1)
                {
                    return RETURN_TYPE_VOID(hayStackMemory + indexCurrentWindowhayStack);
                }
                indexCurrentWindowhayStack += periodRightHalfNeedleMemory;
            }else
            {
                indexCurrentWindowhayStack += indexCurrentByteNeedle - indexRightHalfNeedleMemory + 1;
            }
        }
    }
    
    return RETURN_TYPE_VOID(NULL);
}

/* Return the first location of non-empty NEEDLE within HAYSTACK, or
   NULL.  HAYSTACK_LEN is the minimum known length of HAYSTACK.  This
   method is optimized for LONG_NEEDLE_THRESHOLD <= NEEDLE_LEN.
   Performance is guaranteed to be linear, with an initialization cost
   of 3 * NEEDLE_LEN + (1 << CHAR_BIT) operations.

   If MEMMEM_AVAILABLE does not modify HAYSTACK_LEN (as in memmem), then at
   most 2 * HAYSTACK_LEN - NEEDLE_LEN comparisons occur in searching,
   and sublinear performance O(HAYSTACK_LEN / NEEDLE_LEN) is possible.
   If MEMMEM_AVAILABLE modifies HAYSTACK_LEN (as in strstr), then at most 3 *
   HAYSTACK_LEN - NEEDLE_LEN comparisons occur in searching, and
   sublinear performance is not possible.  */
    static inline void * two_way_long_needle( UChar *hayStackMemory, UInt32 hayStackMemoryLength, UChar *needleMemory,
                                           UInt32 needleMemoryLength)
{
    UInt32 indexCurrentByteNeedle;                           /* Index into current byte of NEEDLE.  */
    UInt32 indexCurrentWindowhayStack;                           /* Index into current window of HAYSTACK.  */
    UInt32 periodRightHalfNeedleMemory;                      /* The period of the right half of needleMemory.  */
    UInt32 indexRightHalfNeedleMemory;                      /* The index of the right half of needleMemory.  */
    UInt32 shift_table[1U << CHAR_BIT]; /* See below.  */
    UInt32 memory;
    UInt32 shift;
    
    /* Factor the needleMemory into two halves, such that the left half is
       smaller than the global period, and the right half is
       periodic (with a period as large as NEEDLE_LEN - suffix).  */
    indexRightHalfNeedleMemory = critical_factorization(needleMemory, needleMemoryLength, &periodRightHalfNeedleMemory);

    /* Populate shift_table.  For each possible byte value c,
       shift_table[c] is the distance from the last occurrence of c to
       the end of NEEDLE, or NEEDLE_LEN if c is absent from the NEEDLE.
       shift_table[NEEDLE[NEEDLE_LEN - 1]] contains the only 0.  */
    for (indexCurrentByteNeedle = 0; indexCurrentByteNeedle < 1U << CHAR_BIT; indexCurrentByteNeedle++)
    {
        shift_table[indexCurrentByteNeedle] = needleMemoryLength;
    }
    
    for (indexCurrentByteNeedle = 0; indexCurrentByteNeedle < needleMemoryLength; indexCurrentByteNeedle++)
    {
        shift_table[CANON_ELEMENT(needleMemory[indexCurrentByteNeedle])] = needleMemoryLength - indexCurrentByteNeedle - 1;
    }

    /* Perform the search.  Each iteration compares the right half
       first.  */
    if (CMP_FUNC(needleMemory, needleMemory + periodRightHalfNeedleMemory, indexRightHalfNeedleMemory) == 0) 
    {
        /* Entire needleMemory is periodic; a mismatch can only advance by the
           period, so use memory to avoid rescanning known occurrences
           of the period.  */
        memory = indexCurrentWindowhayStack = 0;
        
        while (MEMMEM_AVAILABLE(hayStackMemory, hayStackMemoryLength, indexCurrentWindowhayStack, needleMemoryLength)) 
        {
            /* Check the last byte first; if it does not match, then
               shift to the next possible match location.  */
            shift = shift_table[CANON_ELEMENT(hayStackMemory[indexCurrentWindowhayStack + needleMemoryLength - 1])];
            if (0 < shift) 
            {
                if (memory && shift < periodRightHalfNeedleMemory) 
                {
                    /* Since needleMemory is periodic, but the last period has
                       a byte out of place, there can be no match until
                       after the mismatch.  */
                    shift = needleMemoryLength - periodRightHalfNeedleMemory;
                }
                memory = 0;
                indexCurrentWindowhayStack += shift;
                continue;
            }
            /* Scan for matches in right half.  The last byte has
               already been matched, by virtue of the shift table.  */
            indexCurrentByteNeedle = MAX(indexRightHalfNeedleMemory, memory);
            while (indexCurrentByteNeedle < needleMemoryLength - 1
                   && (CANON_ELEMENT(needleMemory[indexCurrentByteNeedle]) == 
                   CANON_ELEMENT(hayStackMemory[indexCurrentByteNeedle + indexCurrentWindowhayStack])))
            {
                ++indexCurrentByteNeedle;
            }
            
            if (needleMemoryLength - 1 <= indexCurrentByteNeedle) 
            {
                /* Scan for matches in left half.  */
                indexCurrentByteNeedle = indexRightHalfNeedleMemory - 1;
                while (memory < indexCurrentByteNeedle + 1
                       && (CANON_ELEMENT(needleMemory[indexCurrentByteNeedle]) == 
                            CANON_ELEMENT(hayStackMemory[indexCurrentByteNeedle + indexCurrentWindowhayStack])))
                {
                    --indexCurrentByteNeedle;
                }
                
                if (indexCurrentByteNeedle + 1 < memory + 1)
                {
                    return RETURN_TYPE_VOID(hayStackMemory + indexCurrentWindowhayStack);
                }
                /* No match, so remember how many repetitions of period
                   on the right half were scanned.  */
                indexCurrentWindowhayStack += periodRightHalfNeedleMemory;
                memory = needleMemoryLength - periodRightHalfNeedleMemory;
            }else
            {
                indexCurrentWindowhayStack += indexCurrentByteNeedle - indexRightHalfNeedleMemory + 1;
                memory = 0;
            }
        }
    }else
    {
        /* The two halves of needleMemory are distinct; no extra memory is
           required, and any mismatch results in a maximal shift.  */
        periodRightHalfNeedleMemory = MAX(indexRightHalfNeedleMemory, needleMemoryLength - indexRightHalfNeedleMemory) + 1;
        indexCurrentWindowhayStack = 0;
        while (MEMMEM_AVAILABLE(hayStackMemory, hayStackMemoryLength, indexCurrentWindowhayStack, needleMemoryLength)) 
        {
            /* Check the last byte first; if it does not match, then
               shift to the next possible match location.  */
            shift = shift_table[CANON_ELEMENT(hayStackMemory[indexCurrentWindowhayStack + needleMemoryLength - 1])];
            if (0 < shift) 
            {
                indexCurrentWindowhayStack += shift;
                continue;
            }
            /* Scan for matches in right half.  The last byte has
               already been matched, by virtue of the shift table.  */
            indexCurrentByteNeedle = indexRightHalfNeedleMemory;
            while (indexCurrentByteNeedle < needleMemoryLength - 1
                   && (CANON_ELEMENT(needleMemory[indexCurrentByteNeedle]) == 
                        CANON_ELEMENT(hayStackMemory[indexCurrentByteNeedle + indexCurrentWindowhayStack])))
            {
                ++indexCurrentByteNeedle;
            }
            
            if (needleMemoryLength - 1 <= indexCurrentByteNeedle) 
            {
                /* Scan for matches in left half.  */
                indexCurrentByteNeedle = indexRightHalfNeedleMemory - 1;
                while (indexCurrentByteNeedle != (UInt32)-1
                       && (CANON_ELEMENT(needleMemory[indexCurrentByteNeedle]) == 
                            CANON_ELEMENT(hayStackMemory[indexCurrentByteNeedle + indexCurrentWindowhayStack])))
                {
                    --indexCurrentByteNeedle;
                }
                if (indexCurrentByteNeedle == (UInt32)-1)
                {
                    return RETURN_TYPE_VOID(hayStackMemory + indexCurrentWindowhayStack);
                }
                indexCurrentWindowhayStack += periodRightHalfNeedleMemory;
            }else
            {
                indexCurrentWindowhayStack += indexCurrentByteNeedle - indexRightHalfNeedleMemory + 1;
            }
        }
    }
    
    return(NULL);
}

