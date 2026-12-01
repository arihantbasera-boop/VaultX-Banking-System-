
#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "accounts.h"
#include "pending.h"
#include "journal.h"

typedef enum {
    EXECUTOR_READY,
    EXECUTOR_INVALID,
    EXECUTOR_ALREADY_PROCESSED,
    EXECUTOR_INSUFFICIENT_FUNDS,
    EXECUTOR_OVERFLOW,
    EXECUTOR_ACCOUNT_LOCKED,
    EXECUTOR_ERROR
} ExecutorResult;

ExecutorResult executor_validate(
    const PendingTransaction *request,
    const BankAccount accounts[MAX_ACCOUNTS],
    const Journal *journal
);

const char *executor_result_text(ExecutorResult result);

#endif
