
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
        puts("ERROR: Could not create transaction.");
        return 1;
    }

    printf("Created transaction ID: %d\n", id);

    if (!pending_save(&manager)) {
        puts("ERROR: Could not save transaction.");
        return 1;
    }

    pending_display(&manager);

    puts("\nSimulating administrator approval...");

    if (!pending_set_status(
            &manager, id, PENDING_APPROVED)) {
        puts("ERROR: Approval failed.");
        return 1;
    }

    if (!pending_save(&manager)) {
        puts("ERROR: Could not save approval.");
        return 1;
    }

    pending_display(&manager);

    if (pending_set_status(
            &manager, id, PENDING_APPROVED)) {
        puts("ERROR: Duplicate approval was accepted.");
        return 1;
    }

    puts("\nDuplicate approval correctly rejected.");

    return 0;
}

