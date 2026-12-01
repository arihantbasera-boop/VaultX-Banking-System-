
#include "executor.h"

#include <stdint.h>
#include <limits.h>
#include <stddef.h>

ExecutorResult executor_validate(
    const PendingTransaction *request,
    const BankAccount accounts[MAX_ACCOUNTS],
    const Journal *journal
) {
    if (!request || !accounts || !journal)
        return EXECUTOR_INVALID;

    if (request->id <= 0 ||
        request->amount_paise <= 0 ||
        request->status != PENDING_APPROVED ||
        journal->count < 0 ||
        journal->count > JOURNAL_MAX_RECORDS)
        return EXECUTOR_INVALID;

    /*
     * Check the journal before allowing execution.
     * Any existing transaction ID requires investigation.
     */
    for (int i = 0; i < journal->count; ++i) {
        if (journal->records[i].transaction_id ==
            request->id)
            return EXECUTOR_ALREADY_PROCESSED;
    }

    const BankAccount *sender = NULL;
    const BankAccount *receiver = NULL;

    for (int i = 0; i < MAX_ACCOUNTS; ++i) {
        if (accounts[i].account_number ==
            request->from_account)
            sender = &accounts[i];

        if (accounts[i].account_number ==
            request->to_account)
            receiver = &accounts[i];
    }

    if (!sender)
        return EXECUTOR_INVALID;

    if (sender->locked)
        return EXECUTOR_ACCOUNT_LOCKED;

    if (sender->balance_paise <
        request->amount_paise)
        return EXECUTOR_INSUFFICIENT_FUNDS;

    if (request->type == PENDING_TRANSFER) {
        if (!receiver ||
            sender == receiver ||
            request->to_account <= 0)
            return EXECUTOR_INVALID;

        if (receiver->balance_paise >
            INT64_MAX - request->amount_paise)
            return EXECUTOR_OVERFLOW;
    }
    else if (request->type == PENDING_WITHDRAWAL) {
        if (request->to_account != 0)
            return EXECUTOR_INVALID;
    }
    else {
        return EXECUTOR_INVALID;
    }

    return EXECUTOR_READY;
}

const char *executor_result_text(ExecutorResult result) {
    switch (result) {
        case EXECUTOR_READY:
            return "Transaction validated and ready.";

        case EXECUTOR_INVALID:
            return "Invalid transaction request.";

        case EXECUTOR_ALREADY_PROCESSED:
            return "Transaction ID already exists in journal.";

        case EXECUTOR_INSUFFICIENT_FUNDS:
            return "Insufficient funds.";

        case EXECUTOR_OVERFLOW:
            return "Recipient balance overflow.";

        case EXECUTOR_ACCOUNT_LOCKED:
            return "Sender account is locked.";

        case EXECUTOR_ERROR:
            return "Execution validation error.";

        default:
            return "Unknown execution result.";
    }
}
