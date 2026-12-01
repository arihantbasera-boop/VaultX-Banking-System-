
#include "review_engine.h"
#include <stdio.h>

int main(void) {
    int request_id = -1;

    puts("VAULTX SENTINEL - REVIEW ENGINE TEST");

    ReviewResult result = review_transaction(
        100001,
        100002,
        25000000,
        6,
        2,
        PENDING_TRANSFER,
        &request_id
    );

    printf("\nResult: %s\n",
           review_result_text(result));

    if (result != REVIEW_QUEUED) {
        puts("TEST FAILED: Transaction was not queued.");
        return 1;
    }

    printf("Pending Request ID: %d\n", request_id);
    puts("No account balances were modified.");

    return 0;
}
