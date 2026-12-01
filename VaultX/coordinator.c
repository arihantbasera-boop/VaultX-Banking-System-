
#include "coordinator.h"
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

CoordinatorResult coordinator_prepare(
    const PendingTransaction *request,
    const BankAccount accounts[MAX_ACCOUNTS],
    Journal *journal
) {
    if (!request || !accounts || !journal)
        return COORDINATOR_INVALID;

    /*
     * Step 11B initially supports transfers only.
     * Withdrawal execution will be added separately.
     */
    if (request->type != PENDING_TRANSFER)
        return COORDINATOR_INVALID;

    ExecutorResult validation =
        executor_validate(request, accounts, journal);

    if (validation == EXECUTOR_ALREADY_PROCESSED)
        return COORDINATOR_ALREADY_RECORDED;

    if (validation != EXECUTOR_READY)
        return COORDINATOR_VALIDATION_FAILED;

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

    if (!sender || !receiver)
        return COORDINATOR_INVALID;

    JournalRecord record = {
        request->id,
        request->from_account,
        request->to_account,
        request->amount_paise,
        sender->balance_paise,
        receiver->balance_paise,
        JOURNAL_PREPARED
    };

    /*
     * Prepare a copy so that a failed save
     * does not modify the live journal.
     */
    Journal *updated = malloc(sizeof(*updated));

    if (!updated)
        return COORDINATOR_JOURNAL_ERROR;

    *updated = *journal;

    if (!journal_add(updated, &record)) {
        free(updated);
        return COORDINATOR_JOURNAL_ERROR;
    }

    if (!journal_save(updated)) {
        free(updated);
        return COORDINATOR_JOURNAL_ERROR;
    }

    *journal = *updated;
    free(updated);

    return COORDINATOR_READY;
}

const char *coordinator_result_text(
    CoordinatorResult result
) {
    switch (result) {
        case COORDINATOR_READY:
            return "Transaction prepared successfully.";

        case COORDINATOR_INVALID:
            return "Invalid transaction request.";

        case COORDINATOR_ALREADY_RECORDED:
            return "Transaction ID already exists in journal.";

        case COORDINATOR_VALIDATION_FAILED:
            return "Transaction validation failed.";

        case COORDINATOR_JOURNAL_ERROR:
            return "Could not save transaction journal.";

        default:
            return "Unknown coordinator result.";
    }
}
