
#ifndef COORDINATOR_H
#define COORDINATOR_H

#include "accounts.h"
#include "pending.h"
#include "journal.h"
#include "executor.h"

typedef enum {
    COORDINATOR_READY,
    COORDINATOR_INVALID,
    COORDINATOR_ALREADY_RECORDED,
    COORDINATOR_VALIDATION_FAILED,
    COORDINATOR_JOURNAL_ERROR
} CoordinatorResult;

/*
 * Prepare an approved transfer for execution.
 *
 * This function does NOT move money.
 * It validates the request and saves a
 * PREPARED journal record.
 */
CoordinatorResult coordinator_prepare(
    const PendingTransaction *request,
    const BankAccount accounts[MAX_ACCOUNTS],
    Journal *journal
);

const char *coordinator_result_text(
    CoordinatorResult result
);

#endif
