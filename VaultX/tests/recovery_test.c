
#include "recovery.h"
#include <stdio.h>

static int run_test(
    const char *name,
    const JournalRecord *record,
    int64_t sender,
    int64_t receiver,
    RecoveryResult expected
) {
    RecoveryResult actual =
        recovery_analyze(record, sender, receiver);

    printf("\nTEST: %s\n", name);
    printf("Result: %s\n", recovery_result_text(actual));

    if (actual == expected) {
        puts("PASS");
        return 1;
    }

    puts("FAIL");
    return 0;
}

int main(void) {
    JournalRecord record = {
        1001,
        100001,
        100002,
        2500000,
        5000000,
        7500000,
        JOURNAL_PREPARED
    };

    int passed = 1;

    puts("VAULTX RECOVERY ENGINE TEST");

    passed &= run_test(
        "Transaction not executed",
        &record,
        5000000,
        7500000,
        RECOVERY_NOT_EXECUTED
    );

    passed &= run_test(
        "Transaction appears executed",
        &record,
        2500000,
        10000000,
        RECOVERY_APPEARS_EXECUTED
    );

    passed &= run_test(
        "Inconsistent balances",
        &record,
        2500000,
        7500000,
        RECOVERY_INCONSISTENT
    );

    passed &= run_test(
        "Invalid negative balance",
        &record,
        -100,
        7500000,
        RECOVERY_INVALID
    );

    puts(passed
        ? "\nALL RECOVERY TESTS PASSED"
        : "\nRECOVERY TEST FAILED");

    return passed ? 0 : 1;
}
