
#include "activity.h"
#include "fraud.h"

#include <stdio.h>
#include <time.h>

int main(void) {
    int account_number = 100001;

    time_t now = time(NULL);

    int count = activity_count_recent(
        account_number,
        now,
        FRAUD_WINDOW_SECONDS
    );

    if (count < 0) {
        puts("ERROR: Could not analyze transaction history.");
        return 1;
    }

    puts("==================================");
    puts("  VAULTX ACTIVITY ANALYZER");
    puts("==================================");

    printf("Account: %d\n", account_number);
    printf("Time window: %d seconds\n",
           FRAUD_WINDOW_SECONDS);
    printf("Recent outgoing transactions: %d\n",
           count);

    if (count >= FRAUD_RAPID_LIMIT)
        puts("ALERT: Rapid transaction activity detected.");
    else
        puts("Activity level: Normal.");

    return 0;
}
