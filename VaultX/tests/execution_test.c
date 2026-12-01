
#include "execution.h"
#include <stdio.h>

static int check(
    ExecutionRecord *record,
    ExecutionState next,
    int expected
) {
    int result = execution_transition(record, next);

    printf("%s -> %s\n",
           result ? "SUCCESS" : "REJECTED",
           execution_state_text(next));

    return result == expected;
}

int main(void) {
    ExecutionRecord record = {
        101,
        EXEC_PENDING,
        0
    };

    int passed = 1;

    puts("VAULTX EXECUTION STATE MACHINE TEST");

    passed &= check(&record, EXEC_APPROVED, 1);
    passed &= check(&record, EXEC_EXECUTING, 1);
    passed &= check(&record, EXEC_COMPLETED, 1);

    /* Duplicate execution must be rejected. */
    passed &= check(&record, EXEC_EXECUTING, 0);
    passed &= check(&record, EXEC_COMPLETED, 0);

    /* Completed transaction cannot be rejected. */
    passed &= check(&record, EXEC_REJECTED, 0);

    if (record.execution_count != 1)
        passed = 0;

    printf("\nFinal State: %s\n",
           execution_state_text(record.state));

    printf("Execution Count: %d\n",
           record.execution_count);

    puts(passed
        ? "\nALL TESTS PASSED"
        : "\nTEST FAILED");

    return passed ? 0 : 1;
}
