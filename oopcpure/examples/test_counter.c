//------------------------------------------------------------------------------
/**
 * @file    test_counter.c
 * @brief   KAT (known-answer-test) for the CounterClass example.
 *
 * Instantiates in caller-provided storage (zero-heap, CALL_CREATE), exercises the
 * life cycle and checks known values. Returns 0 on success.
 *
 * SPDX-License-Identifier: Zlib
 */
#include "Class_Counter.h"
#include <stdio.h>

int main(void)
{
    CounterClass   storage;
    CounterClass * counter;
    uint32_t       failures;

    failures = 0U;

    counter = CALL_CREATE(Counter, &storage, 5U);
    if (counter == NULL)
    {
        printf("FAIL: Create returned NULL\n");
        return(1);
    }

    if (Counter_Increment(counter) != 5U)
    {
        failures++;
    }
    if (Counter_Increment(counter) != 10U)
    {
        failures++;
    }
    if (Counter_Get(counter) != 10U)
    {
        failures++;
    }

    Counter_Destroy(counter);
    counter = NULL;

    if (failures == 0U)
    {
        printf("RESULT: all passed\n");
        return(0);
    }
    printf("RESULT: %u failure(s)\n", (unsigned)failures);
    return(1);
}
