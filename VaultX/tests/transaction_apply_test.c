
#include "transaction_apply.h"
#include <stdio.h>
#include <stdint.h>

int main(void) {
    int passed = 1;

    int64_t sender = 5000000;
    int64_t receiver = 7500000;

    JournalRecord record = {
        1001,
        100001,
        100002,
        1000000,
        5000000,
        7500000,
        JOURNAL_PREPARED
    };

    puts("VAULTX CONTROLLED EXECUTION TEST");

    ApplyResult result =
        transaction_apply(&record, &sender, &receiver);

    if (result != APPLY_SUCCESS ||
        sender != 4000000 ||
        receiver != 8500000 ||
        record.status != JOURNAL_COMMITTED) {
        puts("FAIL: Transaction execution.");
        passed = 0;
    } else {
        puts("PASS: Transaction execution.");
    }

    if (sender + receiver != 12500000) {
        puts("FAIL: Total balance conservation.");
        passed = 0;
    } else {
        puts("PASS: Total balance conservation.");
    }

    result = transaction_apply(
        &record, &sender, &receiver
    );

    if (result != APPLY_ALREADY_EXECUTED ||
        sender != 4000000 ||
        receiver != 8500000) {
        puts("FAIL: Duplicate execution protection.");
        passed = 0;
    } else {
        puts("PASS: Duplicate execution rejected.");
    }

    JournalRecord mismatch = {
        1002,
        100001,
        100002,
        500000,
        5000000,
        7500000,
        JOURNAL_PREPARED
    };

    result = transaction_apply(
        &mismatch, &sender, &receiver
    );

    if (result != APPLY_BALANCE_MISMATCH) {
        puts("FAIL: Balance mismatch detection.");
        passed = 0;
    } else {
        puts("PASS: Balance mismatch detected.");
    }

    puts(passed
        ? "\nALL CONTROLLED EXECUTION TESTS PASSED"
        : "\nCONTROLLED EXECUTION TESTS FAILED");

    return passed ? 0 : 1;
}
