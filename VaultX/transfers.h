
#ifndef TRANSFERS_H
#define TRANSFERS_H

#include "accounts.h"
#include <stdint.h>

typedef enum {
    TRANSFER_OK,
    TRANSFER_INVALID,
    TRANSFER_SAME_ACCOUNT,
    TRANSFER_NOT_FOUND,
    TRANSFER_INSUFFICIENT_FUNDS,
    TRANSFER_OVERFLOW,
    TRANSFER_SAVE_FAILED,
    TRANSFER_HISTORY_FAILED,
    TRANSFER_FRAUD_BLOCKED,
    TRANSFER_FRAUD_REVIEW,
    TRANSFER_QUEUED,
    TRANSFER_VERIFICATION_REQUIRED,
    TRANSFER_REVIEW_ERROR
} TransferResult;

TransferResult transfer_money(
    BankAccount accounts[MAX_ACCOUNTS],
    int from_number,
    int to_number,
    int64_t amount
);

const char *transfer_message(TransferResult result);

#endif
