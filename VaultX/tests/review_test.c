
#include "pending.h"
#include <stdio.h>

int main(void) {
    PendingManager manager;

    int loaded = pending_load(&manager);

    if (loaded < 0) {
        puts("ERROR: Could not load pending records.");
        return 1;
    }

    int id = pending_add(
        &manager,
        100001,
        100002,
        25000000,
        75,
        PENDING_TRANSFER
    );

    if (id < 0) {
        puts("ERROR: Could not create pending request.");
        return 1;
    }

    if (!pending_save(&manager)) {
        puts("ERROR: Could not save pending request.");
        return 1;
    }

    printf("\nPending request created successfully.\n");
    printf("Transaction ID: %d\n", id);
    printf("Amount: Rs. 250000.00\n");
    printf("Risk Score: 75/100\n");
    puts("Status: PENDING REVIEW");
    puts("No account balances were modified.");

    return 0;
}
