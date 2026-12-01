#include <stdio.h>
#include <stdint.h>
#include <assert.h>

/* White-box test of CAN error counter saturation. */
#include "can_error.c"

int main(void)
{
    can_error_init();

    error_counters[CAN_ERROR_TX_FAILURE] = UINT32_MAX;

    can_error_record(CAN_ERROR_TX_FAILURE);

    assert(error_counters[CAN_ERROR_TX_FAILURE] == UINT32_MAX);

    printf("[PASS] CAN error counter saturates at UINT32_MAX\n");
    printf("RESULT: CAN SATURATION TEST PASSED\n");

    return 0;
}
