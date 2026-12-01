
#include "executor.h"
#include <stdio.h>

static int check(
    const char *name,
    ExecutorResult actual,
    ExecutorResult expected
) {
    printf("%s: %s\n",
           name,
           executor_result_text(actual));

    return actual == expected;
}

int main(void) {
    BankAccount accounts[MAX_ACCOUNTS];
    accounts_initialize(accounts);

    Journal journal;
    journal_init(&journal);

    PendingTransaction request = {
        101,
        100001,
        100002,
        100000,
        75,
        PENDING_TRANSFER,
        PENDING_APPROVED
    };

    int passed = 1;

    passed &= check(
        "Valid approved transfer",
        executor_validate(&request, accounts, &journal),
        EXECUTOR_READY
    );

    request.status = PENDING_REJECTED;

    passed &= check(
        "Rejected request",
        executor_validate(&request, accounts, &journal),
        EXECUTOR_INVALID
    );

    request.status = PENDING_APPROVED;
    request.amount_paise = INT64_MAX;

    passed &= check(
        "Insufficient funds",
        executor_validate(&request, accounts, &journal),
        EXECUTOR_INSUFFICIENT_FUNDS
    );

    request.amount_paise = 100000;

    JournalRecord record = {
        101,
        100001,
        100002,
        100000,
        5000000,
        7500000,
        JOURNAL_COMMITTED
    };

    if (!journal_add(&journal, &record)) {
        puts("Could not prepare duplicate test.");
        return 1;
    }

    passed &= check(
        "Duplicate transaction ID",
        executor_validate(&request, accounts, &journal),
        EXECUTOR_ALREADY_PROCESSED
    );

    puts(passed
        ? "\nALL EXECUTOR TESTS PASSED"
        : "\nEXECUTOR TEST FAILED");

    return passed ? 0 : 1;
}
