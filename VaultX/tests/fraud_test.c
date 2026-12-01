
#include <stdio.h>
#include "fraud.h"

static void run_test(const char *name,
                     int64_t amount,
                     int recent,
                     int failed) {
    FraudInput input = {
        100001, amount, recent, failed, 0
    };

    FraudResult result = fraud_evaluate(&input);

    printf("\nTEST: %s\n", name);
    printf("Risk Score: %d/100\n", result.risk_score);
    printf("Decision: %s\n",
           fraud_decision_text(result.decision));
}

int main(void) {
    puts("VAULTX SENTINEL 2.0 - TEST SUITE");

    run_test("Normal transaction",
             1000000, 1, 0);

    run_test("Large legitimate transaction",
             7500000, 1, 0);

    run_test("Very large transaction",
             25000000, 1, 0);

    run_test("Large + rapid activity",
             7500000, 6, 0);

    run_test("Multiple suspicious indicators",
             25000000, 6, 2);

    return 0;
}
