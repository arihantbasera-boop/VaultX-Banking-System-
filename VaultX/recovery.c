
#include "recovery.h"

#include <stdint.h>
#include <limits.h>
#include <stddef.h>

RecoveryResult recovery_analyze(
    const JournalRecord *record,
    int64_t current_sender,
    int64_t current_receiver
) {
    if (record == NULL ||
        record->transaction_id <= 0 ||
        record->from_account <= 0 ||
        record->to_account <= 0 ||
        record->from_account == record->to_account ||
        record->amount_paise <= 0 ||
        record->sender_before < record->amount_paise ||
        record->receiver_before < 0 ||
        record->receiver_before >
            INT64_MAX - record->amount_paise ||
        current_sender < 0 ||
        current_receiver < 0) {
        return RECOVERY_INVALID;
    }

    int64_t expected_sender =
        record->sender_before - record->amount_paise;

    int64_t expected_receiver =
        record->receiver_before + record->amount_paise;

    if (current_sender == record->sender_before &&
        current_receiver == record->receiver_before) {
        return RECOVERY_NOT_EXECUTED;
    }

    if (current_sender == expected_sender &&
        current_receiver == expected_receiver) {
        return RECOVERY_APPEARS_EXECUTED;
    }

    return RECOVERY_INCONSISTENT;
}

const char *recovery_result_text(RecoveryResult result) {
    switch (result) {
        case RECOVERY_NOT_EXECUTED:
            return "Balances match original snapshot.";

        case RECOVERY_APPEARS_EXECUTED:
            return "Balances match expected post-transfer snapshot.";

        case RECOVERY_INCONSISTENT:
            return "Inconsistent or ambiguous balances.";

        case RECOVERY_INVALID:
            return "Invalid recovery record or balances.";

        default:
            return "Unknown recovery result.";
    }
}
