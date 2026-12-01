
#ifndef REVIEW_ENGINE_H
#define REVIEW_ENGINE_H

#include "fraud.h"
#include "pending.h"

typedef enum {
    REVIEW_APPROVED,
    REVIEW_VERIFICATION_REQUIRED,
    REVIEW_QUEUED,
    REVIEW_BLOCKED,
    REVIEW_ERROR
} ReviewResult;

ReviewResult review_transaction(
    int from_account,
    int to_account,
    int64_t amount,
    int recent_transactions,
    int failed_attempts,
    PendingType type,
    int *request_id
);

const char *review_result_text(ReviewResult result);

#endif
