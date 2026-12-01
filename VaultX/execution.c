
#include "execution.h"

int execution_transition(
    ExecutionRecord *record,
    ExecutionState next
) {
    if (!record || record->transaction_id <= 0)
        return 0;

    ExecutionState current = record->state;

    if (current == EXEC_PENDING &&
        (next == EXEC_APPROVED ||
         next == EXEC_REJECTED)) {

        record->state = next;
        return 1;
    }

    if (current == EXEC_APPROVED &&
        next == EXEC_EXECUTING) {

        record->state = EXEC_EXECUTING;
        return 1;
    }

    if (current == EXEC_EXECUTING &&
        next == EXEC_COMPLETED) {

        if (record->execution_count != 0)
            return 0;

        record->execution_count = 1;
        record->state = EXEC_COMPLETED;
        return 1;
    }

    if (current == EXEC_EXECUTING &&
        next == EXEC_RECOVERY_REQUIRED) {

        record->state = EXEC_RECOVERY_REQUIRED;
        return 1;
    }

    return 0;
}

const char *execution_state_text(ExecutionState state) {
    switch (state) {
        case EXEC_PENDING:
            return "PENDING";

        case EXEC_APPROVED:
            return "APPROVED";

        case EXEC_EXECUTING:
            return "EXECUTING";

        case EXEC_COMPLETED:
            return "COMPLETED";

        case EXEC_REJECTED:
            return "REJECTED";

        case EXEC_RECOVERY_REQUIRED:
            return "RECOVERY REQUIRED";

        default:
            return "UNKNOWN";
    }
}
