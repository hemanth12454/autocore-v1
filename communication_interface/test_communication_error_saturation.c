#include <stdio.h>
#include <stdint.h>
#include <assert.h>

/* White-box test of communication error counter saturation. */
#include "communication_error.c"

int main(void)
{
    communication_error_init();

    error_counters[COMM_ERROR_TX_FAILURE] = UINT32_MAX;

    communication_error_record(COMM_ERROR_TX_FAILURE);

    assert(error_counters[COMM_ERROR_TX_FAILURE] == UINT32_MAX);

    printf("[PASS] Communication error counter saturates at UINT32_MAX\n");
    printf("RESULT: COMMUNICATION SATURATION TEST PASSED\n");

    return 0;
}
