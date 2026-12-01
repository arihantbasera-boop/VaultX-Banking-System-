
#include "coordinator.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static int check(const char *name,
                 CoordinatorResult actual,
                 CoordinatorResult expected) {
    int passed = actual == expected;

    printf("[%s] %s\n",
           passed ? "PASS" : "FAIL", name);

    if (!passed) {
        printf("Expected result: %s\n",
               coordinator_result_text(expected));
        printf("Actual result: %s\n",
               coordinator_result_text(actual));
    }

    return passed;
}

int main(void) {
    int passed = 1;

    BankAccount accounts[MAX_ACCOUNTS];
    accounts_initialize(accounts);

    Journal *journal = malloc(sizeof(*journal));

    if (!journal) {
        puts("ERROR: Memory allocation failed.");
        return 1;
    }

    journal_init(journal);

    PendingTransaction request = {
        501,
        100001,
        100002,
        100000,
        15,
        PENDING_TRANSFER,
        PENDING_APPROVED
    };

    puts("====================================");
    puts(" VAULTX COORDINATOR TEST SUITE");
    puts("====================================");

    /* TEST 1: Valid approved transaction */
    CoordinatorResult result = coordinator_prepare(
        &request, accounts, journal
    );

    passed &= check(
        "Valid transaction preparation",
        result,
        COORDINATOR_READY
    );

    /* TEST 2: Duplicate transaction ID */
    result = coordinator_prepare(
        &request, accounts, journal
    );

    passed &= check(
        "Duplicate transaction prevention",
        result,
        COORDINATOR_ALREADY_RECORDED
    );

    /* TEST 3: Rejected request */
    request.id = 502;
    request.status = PENDING_REJECTED;

    result = coordinator_prepare(
        &request, accounts, journal
    );

    passed &= check(
        "Rejected transaction validation",
        result,
        COORDINATOR_VALIDATION_FAILED
    );

    /* TEST 4: Insufficient funds */
    request.id = 503;
    request.status = PENDING_APPROVED;
    request.amount_paise = INT64_MAX;

    result = coordinator_prepare(
        &request, accounts, journal
    );

    passed &= check(
        "Insufficient funds validation",
        result,
        COORDINATOR_VALIDATION_FAILED
    );

    /* TEST 5: Verify journal record */
    int found = 0;

    for (int i = 0; i < journal->count; i++) {
        if (journal->records[i].transaction_id == 501 &&
            journal->records[i].status == JOURNAL_PREPARED) {
            found = 1;
        }
    }

    printf("[%s] Journal PREPARED record\n",
           found ? "PASS" : "FAIL");

    if (!found)
        passed = 0;

    /* TEST 6: Verify saved journal */
    Journal *reloaded = malloc(sizeof(*reloaded));

    if (!reloaded) {
        free(journal);
        return 1;
    }

    if (journal_load(reloaded) != 1) {
        puts("[FAIL] Journal reload");
        passed = 0;
    } else {
        int persisted = 0;

        for (int i = 0; i < reloaded->count; i++) {
            if (reloaded->records[i].transaction_id == 501 &&
                reloaded->records[i].status == JOURNAL_PREPARED)
                persisted = 1;
        }

        printf("[%s] Journal persistence\n",
               persisted ? "PASS" : "FAIL");

        if (!persisted)
            passed = 0;
    }

    free(reloaded);
    free(journal);

    puts("\n====================================");

    if (passed)
        puts("ALL COORDINATOR TESTS PASSED");
    else
        puts("COORDINATOR TESTS FAILED");

    return passed ? 0 : 1;
}
