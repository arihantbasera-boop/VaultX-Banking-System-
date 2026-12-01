
#ifndef EXECUTION_H
#define EXECUTION_H

typedef enum {
    EXEC_PENDING = 0,
    EXEC_APPROVED = 1,
    EXEC_EXECUTING = 2,
    EXEC_COMPLETED = 3,
    EXEC_REJECTED = 4,
    EXEC_RECOVERY_REQUIRED = 5
} ExecutionState;

typedef struct {
    int transaction_id;
    ExecutionState state;
    int execution_count;
} ExecutionRecord;

int execution_transition(
    ExecutionRecord *record,
    ExecutionState next
);

const char *execution_state_text(ExecutionState state);

#endif
