
#include "transaction_apply.h"
#include <stddef.h>
#include <stdint.h>
#include <limits.h>

ApplyResult transaction_apply(
    JournalRecord *record,
    int64_t *sender_balance,
    int64_t *receiver_balance
) {
    if (!record || !sender_balance || !receiver_balance ||
        sender_balance == receiver_balance ||
        record->transaction_id <= 0 ||
        record->from_account <= 0 ||
        record->to_account <= 0 ||
        record->from_account == record->to_account ||
        record->amount_paise <= 0 ||
        record->sender_before < record->amount_paise ||
        record->receiver_before < 0 ||
        record->receiver_before >
            INT64_MAX - record->amount_paise ||
        *sender_balance < 0 || *receiver_balance < 0)
        return APPLY_INVALID;

    if (record->status == JOURNAL_COMMITTED)
        return APPLY_ALREADY_EXECUTED;

    if (record->status != JOURNAL_PREPARED)
        return APPLY_INVALID;

    if (*sender_balance != record->sender_before ||
        *receiver_balance != record->receiver_before)
        return APPLY_BALANCE_MISMATCH;

    int64_t new_sender =
        *sender_balance - record->amount_paise;

    int64_t new_receiver =
        *receiver_balance + record->amount_paise;

    *sender_balance = new_sender;
    *receiver_balance = new_receiver;

    /*
     * Mark the in-memory record as committed.
     * No disk persistence occurs in this function.
     */
    record->status = JOURNAL_COMMITTED;

    return APPLY_SUCCESS;
}

const char *apply_result_text(ApplyResult result) {
    switch (result) {
        case APPLY_SUCCESS:
            return "Transaction applied in memory.";

        case APPLY_ALREADY_EXECUTED:
            return "Transaction already marked committed.";

        case APPLY_INVALID:
            return "Invalid transaction or account data.";

        case APPLY_BALANCE_MISMATCH:
            return "Account balances differ from journal snapshot.";

        default:
            return "Unknown transaction result.";
    }
}
