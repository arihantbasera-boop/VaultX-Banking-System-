
#ifndef TRANSACTION_APPLY_H
#define TRANSACTION_APPLY_H

#include "journal.h"
#include <stdint.h>

typedef enum {
    APPLY_SUCCESS,
    APPLY_ALREADY_EXECUTED,
    APPLY_INVALID,
    APPLY_BALANCE_MISMATCH
} ApplyResult;

ApplyResult transaction_apply(
    JournalRecord *record,
    int64_t *sender_balance,
    int64_t *receiver_balance
);

const char *apply_result_text(ApplyResult result);

#endif
