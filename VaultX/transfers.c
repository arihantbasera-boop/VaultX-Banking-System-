
#include "transfers.h"
#include "storage.h"
#include "review_engine.h"
#include "activity.h"
#include "fraud.h"
#include <time.h>
#include <stdint.h>
#include <limits.h>
#include <stdio.h>

TransferResult transfer_money(
    BankAccount accounts[MAX_ACCOUNTS],
    int from_number,
    int to_number,
    int64_t amount
) {
    if (amount <= 0)
        return TRANSFER_INVALID;

    if (from_number == to_number)
        return TRANSFER_SAME_ACCOUNT;

    BankAccount *from =
        accounts_find(accounts, from_number);

    BankAccount *to =
        accounts_find(accounts, to_number);

    if (!from || !to)
        return TRANSFER_NOT_FOUND;

    if (from->locked)
        return TRANSFER_INVALID;

    if (from->balance_paise < amount)
        return TRANSFER_INSUFFICIENT_FUNDS;

    if (to->balance_paise > INT64_MAX - amount)
        return TRANSFER_OVERFLOW;

    /*
     * Step 9B: Sentinel 2.0 review engine.
     *
     * Recent transaction count is temporarily 0.
     * Actual history-based analysis comes next.
     */

/* Count real outgoing transactions in the last 120 seconds. */
time_t now = time(NULL);

if (now == (time_t)-1) {
    puts("ERROR: System clock unavailable.");
    return TRANSFER_REVIEW_ERROR;
}

int recent = activity_count_recent(
    from_number,
    now,
    FRAUD_WINDOW_SECONDS
);

if (recent < 0) {
    puts("ERROR: Cannot analyze transaction history.");
    return TRANSFER_REVIEW_ERROR;
}

printf("\nRecent outgoing transactions: %d\n", recent);

int request_id = -1;

ReviewResult review = review_transaction(
    from_number,
    to_number,
    amount,
    recent,
    from->failed_attempts,
    PENDING_TRANSFER,
    &request_id
);


    if (review == REVIEW_QUEUED) {
        printf("Pending Request ID: %d\n", request_id);
        return TRANSFER_QUEUED;
    }

    if (review == REVIEW_VERIFICATION_REQUIRED)
        return TRANSFER_VERIFICATION_REQUIRED;

    if (review == REVIEW_BLOCKED)
        return TRANSFER_FRAUD_BLOCKED;

    if (review == REVIEW_ERROR)
        return TRANSFER_REVIEW_ERROR;

    /*
     * Only an approved transaction reaches here.
     */
    int64_t old_from = from->balance_paise;
    int64_t old_to = to->balance_paise;

    from->balance_paise -= amount;
    to->balance_paise += amount;

    if (!storage_save(accounts)) {
        from->balance_paise = old_from;
        to->balance_paise = old_to;
        return TRANSFER_SAVE_FAILED;
    }

    int debit_logged = storage_log(
        from_number,
        "TRANSFER_OUT",
        amount,
        from->balance_paise
    );

    int credit_logged = storage_log(
        to_number,
        "TRANSFER_IN",
        amount,
        to->balance_paise
    );

    if (debit_logged && credit_logged)
        return TRANSFER_OK;

    return TRANSFER_HISTORY_FAILED;
}

const char *transfer_message(TransferResult result) {
    switch (result) {
        case TRANSFER_OK:
            return "Transfer completed successfully.";

        case TRANSFER_INVALID:
            return "Invalid transfer amount or sender.";

        case TRANSFER_SAME_ACCOUNT:
            return "Cannot transfer to the same account.";

        case TRANSFER_NOT_FOUND:
            return "Destination account not found.";

        case TRANSFER_INSUFFICIENT_FUNDS:
            return "Insufficient funds.";

        case TRANSFER_OVERFLOW:
            return "Recipient balance limit exceeded.";

        case TRANSFER_SAVE_FAILED:
            return "Transfer cancelled: storage failure.";

        case TRANSFER_HISTORY_FAILED:
            return "Balances saved, but history is incomplete.";

        case TRANSFER_FRAUD_BLOCKED:
            return "Transfer blocked by Sentinel.";

        case TRANSFER_FRAUD_REVIEW:
        case TRANSFER_VERIFICATION_REQUIRED:
            return "Additional verification required. No money moved.";

        case TRANSFER_QUEUED:
            return "Transfer frozen and queued for admin review.";

        case TRANSFER_REVIEW_ERROR:
            return "Review system unavailable. No transfer made.";
    }

    return "Unknown transfer result.";
}
