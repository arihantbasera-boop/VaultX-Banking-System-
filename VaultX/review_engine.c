
#include "review_engine.h"

#include <stdio.h>
#include <time.h>

ReviewResult review_transaction(
    int from_account,
    int to_account,
    int64_t amount,
    int recent_transactions,
    int failed_attempts,
    PendingType type,
    int *request_id
) {
    if (request_id)
        *request_id = -1;

    if (from_account <= 0 || amount <= 0 ||
        recent_transactions < 0 ||
        failed_attempts < 0 ||
        (type != PENDING_TRANSFER &&
         type != PENDING_WITHDRAWAL) ||
        (type == PENDING_TRANSFER &&
         (to_account <= 0 ||
          to_account == from_account)) ||
        (type == PENDING_WITHDRAWAL &&
         to_account != 0)) {
        return REVIEW_ERROR;
    }

    FraudInput input = {
        from_account,
        amount,
        recent_transactions,
        failed_attempts,
        time(NULL)
    };

    FraudResult risk = fraud_evaluate(&input);

    printf("\n========== VAULTX SENTINEL ==========\n");
    printf("Risk Score : %d/100\n", risk.risk_score);
    printf("Decision   : %s\n",
           fraud_decision_text(risk.decision));

    if (risk.decision == FRAUD_APPROVE)
        return REVIEW_APPROVED;

    if (risk.decision == FRAUD_REVIEW)
        return REVIEW_VERIFICATION_REQUIRED;

    if (risk.decision == FRAUD_BLOCK)
        return REVIEW_BLOCKED;

    if (risk.decision == FRAUD_FREEZE) {
        PendingManager manager;

        if (pending_load(&manager) < 0) {
            puts("ERROR: Could not load review queue.");
            return REVIEW_ERROR;
        }

        int id = pending_add(
            &manager,
            from_account,
            to_account,
            amount,
            risk.risk_score,
            type
        );

        if (id < 0) {
            puts("ERROR: Review queue is full.");
            return REVIEW_ERROR;
        }

        if (!pending_save(&manager)) {
            puts("ERROR: Could not save pending request.");
            return REVIEW_ERROR;
        }

        if (request_id)
            *request_id = id;

        return REVIEW_QUEUED;
    }

    return REVIEW_ERROR;
}

const char *review_result_text(ReviewResult result) {
    switch (result) {
        case REVIEW_APPROVED:
            return "Transaction passed fraud screening.";

        case REVIEW_VERIFICATION_REQUIRED:
            return "Additional verification required.";

        case REVIEW_QUEUED:
            return "Transaction frozen and sent for admin review.";

        case REVIEW_BLOCKED:
            return "Transaction blocked by VaultX Sentinel.";

        case REVIEW_ERROR:
            return "Transaction review failed.";

        default:
            return "Unknown review result.";
    }
}
