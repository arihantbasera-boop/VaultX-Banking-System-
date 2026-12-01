
#ifndef FRAUD_H
#define FRAUD_H

#include <stdint.h>
#include <time.h>

#define FRAUD_LARGE_AMOUNT 5000000LL
#define FRAUD_VERY_LARGE_AMOUNT 20000000LL
#define FRAUD_RAPID_LIMIT 5
#define FRAUD_WINDOW_SECONDS 120

typedef enum {
    FRAUD_APPROVE,
    FRAUD_REVIEW,
    FRAUD_FREEZE,
    FRAUD_BLOCK
} FraudDecision;

typedef struct {
    int account_number;
    int64_t amount_paise;
    int recent_transactions;
    int failed_login_attempts;
    time_t timestamp;
} FraudInput;

typedef struct {
    int risk_score;
    FraudDecision decision;
    int large_amount_detected;
    int rapid_activity_detected;
    int suspicious_login_detected;
    int very_large_amount_detected;
} FraudResult;

FraudResult fraud_evaluate(const FraudInput *input);

const char *fraud_decision_text(FraudDecision decision);

#endif
