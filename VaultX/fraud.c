
#include "fraud.h"
#include <stddef.h>

FraudResult fraud_evaluate(const FraudInput *input) {
    FraudResult result = {0};

    if (input == NULL ||
        input->amount_paise <= 0 ||
        input->recent_transactions < 0 ||
        input->failed_login_attempts < 0) {
        result.risk_score = 100;
        result.decision = FRAUD_BLOCK;
        return result;
    }

    if (input->amount_paise > FRAUD_LARGE_AMOUNT) {
        result.risk_score += 15;
        result.large_amount_detected = 1;
    }

    if (input->amount_paise > FRAUD_VERY_LARGE_AMOUNT) {
        result.risk_score += 15;
        result.very_large_amount_detected = 1;
    }

    if (input->recent_transactions >= FRAUD_RAPID_LIMIT) {
        result.risk_score += 25;
        result.rapid_activity_detected = 1;
    }

    if (input->failed_login_attempts >= 2) {
        result.risk_score += 20;
        result.suspicious_login_detected = 1;
    }

    if (result.risk_score > 100)
        result.risk_score = 100;

    if (result.risk_score >= 80)
        result.decision = FRAUD_BLOCK;
    else if (result.risk_score >= 60)
        result.decision = FRAUD_FREEZE;
    else if (result.risk_score >= 30)
        result.decision = FRAUD_REVIEW;
    else
        result.decision = FRAUD_APPROVE;

    return result;
}

const char *fraud_decision_text(FraudDecision decision) {
    switch (decision) {
        case FRAUD_APPROVE:
            return "APPROVED";

        case FRAUD_REVIEW:
            return "ADDITIONAL VERIFICATION REQUIRED";

        case FRAUD_FREEZE:
            return "FROZEN - PENDING ADMIN REVIEW";

        case FRAUD_BLOCK:
            return "BLOCKED";

        default:
            return "UNKNOWN";
    }
}
