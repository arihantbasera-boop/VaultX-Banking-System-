#include "ui.h"
#include "approved_execute.h"
#include "fraud.h"
#include "admin.h"
#include "demo_reset.h"
#include "banking.h"
#include "accounts.h"
#include "storage.h"
#include "transfers.h"
#include "activity.h"
#include "review_engine.h"
#include <time.h>
#include <stdio.h>
#include <stdint.h>
#include <ctype.h>
#include <string.h>
#include <limits.h>
#include <stdlib.h>
#include <errno.h>

static int read_line(char *buf, size_t size) {
    if (!fgets(buf, (int)size, stdin))
        return 0;

    size_t n = strlen(buf);

    if (n && buf[n - 1] == '\n') {
        buf[n - 1] = '\0';
        return 1;
    }

    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
    return 0;
}

static int read_amount(int64_t *result) {
    char buf[128];

    if (!read_line(buf, sizeof buf))
        return 0;

    const unsigned char *p = (const unsigned char *)buf;

    while (isspace(*p))
        p++;

    if (*p == '+')
        p++;

    if (!isdigit(*p))
        return 0;

    int64_t rupees = 0;
    int64_t paise = 0;

    while (isdigit(*p)) {
        int d = *p++ - '0';

        if (rupees > (INT64_MAX / 100 - d) / 10)
            return 0;

        rupees = rupees * 10 + d;
    }

    if (*p == '.') {
        p++;

        if (!isdigit(*p))
            return 0;

        paise = (*p++ - '0') * 10;

        if (isdigit(*p))
            paise += *p++ - '0';

        if (isdigit(*p))
            return 0;
    }

    while (isspace(*p))
        p++;

    if (*p || rupees > (INT64_MAX - paise) / 100)
        return 0;

    *result = rupees * 100 + paise;
    return *result > 0;
}

/* Standard ATM mode: mandatory hackathon requirements. */
static int banking_menu(Account *account) {
    char choice[64];

    for (;;) {
        ui_section("BANKING OPERATIONS");
        puts("1. Check balance");
        puts("2. Deposit");
        puts("3. Withdraw");
        puts("4. Exit / Logout");

        printf("Choose an option: ");

        if (!read_line(choice, sizeof choice))
            return 0;

        if (strcmp(choice, "4") == 0)
            return 1;

        if (strcmp(choice, "1") == 0) {
            printf("Available balance: ");
            print_money(account->balance_paise);
            puts("");
        }
        else if (strcmp(choice, "2") == 0 ||
                 strcmp(choice, "3") == 0) {

            int64_t amount;

            printf("Enter amount (e.g. 1250.50): ");

            if (!read_amount(&amount)) {
                puts("Invalid amount. Use a positive amount with up to 2 decimals.");
                continue;
            }

            int ok = strcmp(choice, "2") == 0
                ? deposit(account, amount)
                : withdraw(account, amount);

            if (!ok) {
                puts("Transaction rejected: insufficient funds or invalid amount.");
                continue;
            }

            puts("Transaction successful.");
            printf("Updated balance: ");
            print_money(account->balance_paise);
            puts("");
        }
        else {
            puts("Invalid menu option. Try again.");
        }
    }
}

/* Advanced banking mode. */
static void advanced_mode(
    BankAccount accounts[MAX_ACCOUNTS]
) {
    char input[64];
    char pin[32];

    ui_section("ADVANCED BANKING | DEMO");

    printf("Account number: ");

    if (!read_line(input, sizeof input))
        return;

    char *end;
    errno = 0;

    long n = strtol(input, &end, 10);

    if (errno || end == input || *end ||
        n < 0 || n > INT_MAX) {
        puts("Invalid account number.");
        return;
    }

    BankAccount *user = accounts_find(accounts, (int)n);

    if (!user) {
        puts("Account not found.");
        return;
    }

    if (user->locked) {
        puts("Account locked due to repeated incorrect PIN attempts.");
        return;
    }

    printf("PIN (visible in this educational demo): ");

    if (!read_line(pin, sizeof pin))
        return;

    if (!accounts_authenticate(user, pin)) {
        if (!storage_save(accounts))
            puts("WARNING: Failed to persist login status.");

        puts(user->locked
            ? "Account locked after three incorrect PIN attempts."
            : "Incorrect PIN.");
        return;
    }

    if (!storage_save(accounts)) {
        puts("Storage unavailable; login cancelled.");
        return;
    }

    printf("Welcome, %s (Account %d).\n",
           user->holder_name,
           user->account_number);

    char choice[64];

    for (;;) {
        ui_section("BANKING OPERATIONS");
        puts("1. Check balance");
        puts("2. Deposit");
        puts("3. Withdraw");
        puts("4. Transaction history");
        puts("5. Transfer money");
        puts("6. Logout");

        printf("Choose an option: ");

        if (!read_line(choice, sizeof choice))
            return;

        if (strcmp(choice, "6") == 0) {
            puts("Logged out successfully.");
            return;
        }

        if (strcmp(choice, "1") == 0) {
            printf("Available balance: ");
            print_money(user->balance_paise);
            puts("");
        }
        else if (strcmp(choice, "4") == 0) {
            storage_history(user->account_number);
        }
        else if (strcmp(choice, "5") == 0) {
            char destination[64];
            char *end;

            printf("Destination account number: ");

            if (!read_line(destination, sizeof destination))
                return;

            errno = 0;
            long target = strtol(destination, &end, 10);

            if (errno || end == destination ||
                *end || target <= 0 ||
                target > INT_MAX) {

                puts("Invalid destination account number.");
                continue;
            }

            int64_t amount;

            printf("Amount to transfer (e.g. 1250.50): ");

            if (!read_amount(&amount)) {
                puts("Invalid amount.");
                continue;
            }

            TransferResult result = transfer_money(
                accounts,
                user->account_number,
                (int)target,
                amount
            );

            puts(transfer_message(result));

            if (result == TRANSFER_OK ||
                result == TRANSFER_HISTORY_FAILED) {

                printf("Updated balance: ");
                print_money(user->balance_paise);
                puts("");
            }
        }
        else if (strcmp(choice, "2") == 0 ||
                 strcmp(choice, "3") == 0) {

            int64_t amount;

            printf("Enter amount (e.g. 1250.50): ");

            if (!read_amount(&amount)) {
                puts("Invalid amount.");
                continue;
            }

            Account updated = {user->balance_paise};

            int is_deposit = strcmp(choice, "2") == 0;
        

/* STEP 9E: Real-time withdrawal fraud monitoring */
if (!is_deposit) {
    time_t now = time(NULL);

    if (now == (time_t)-1) {
        puts("ERROR: System clock unavailable.");
        continue;
    }

    /* Validate funds before fraud screening. */
    if (amount > user->balance_paise) {
        puts("Withdrawal rejected: insufficient funds.");
        continue;
    }

    int recent = activity_count_recent(
        user->account_number,
        now,
        FRAUD_WINDOW_SECONDS
    );

    if (recent < 0) {
        puts("ERROR: Cannot analyze transaction history.");
        puts("Withdrawal cancelled for safety.");
        continue;
    }

    printf("\nRecent outgoing transactions: %d\n", recent);

    int request_id = -1;

    ReviewResult review = review_transaction(
        user->account_number,
        0,
        amount,
        recent,
        user->failed_attempts,
        PENDING_WITHDRAWAL,
        &request_id
    );

    if (review == REVIEW_QUEUED) {
        printf("Withdrawal frozen. Request ID: %d\n",
               request_id);
        puts("Awaiting administrator review.");
        puts("No money has been deducted.");
        continue;
    }

    if (review == REVIEW_VERIFICATION_REQUIRED) {
        puts("Additional verification required.");
        puts("Withdrawal has not been processed.");
        continue;
    }

    if (review == REVIEW_BLOCKED) {
        puts("Withdrawal blocked by VaultX Sentinel.");
        puts("Your balance remains unchanged.");
        continue;
    }

    if (review == REVIEW_ERROR) {
        puts("Security review unavailable.");
        puts("Withdrawal cancelled.");
        continue;
    }

    /* REVIEW_APPROVED:
       Continue to the existing withdrawal logic below. */
}


            int ok = is_deposit
                ? deposit(&updated, amount)
                : withdraw(&updated, amount);

            if (!ok) {
                puts("Transaction rejected: insufficient funds or invalid amount.");
                continue;
            }

            int64_t previous = user->balance_paise;
            user->balance_paise = updated.balance_paise;

            if (!storage_save(accounts)) {
                user->balance_paise = previous;
                puts("Transaction cancelled: failed to save balance.");
                continue;
            }

            if (!storage_log(
                    user->account_number,
                    is_deposit ? "DEPOSIT" : "WITHDRAW",
                    amount,
                    user->balance_paise)) {

                puts("WARNING: Balance saved, but history write failed.");
            }

            puts("Transaction successful.");

            printf("Updated balance: ");
            print_money(user->balance_paise);
            puts("");
        }
        else {
            puts("Invalid menu option. Try again.");
        }
    }
}

int main(void) {
    ui_init();
    Account standard = {5000000};

    BankAccount accounts[MAX_ACCOUNTS];
    accounts_initialize(accounts);

    int load = storage_load(accounts);

    if (load == -1) {
        puts("ERROR: Account file is invalid. Back it up or repair it before restarting.");
        return 1;
    }

    if (load == 0 && !storage_save(accounts)) {
        puts("ERROR: Cannot initialize account storage.");
        return 1;
    }

    char choice[64];

    ui_title("VAULTX | BANKING SYSTEM", "C Edition  -  Secure Banking Simulator");

    for (;;) {
        ui_title("VAULTX CONTROL CENTER", "Choose an operating mode");
        puts("1. Standard ATM (Problem 6)");
        puts("2. Advanced banking (PIN login)");
        puts("3. Administrator console (demo)");
        puts("4. Reset demo data (admin only)");
        puts("5. Exit VaultX");

        printf("Choose a mode: ");

        if (!read_line(choice, sizeof choice))
            break;

        if (strcmp(choice, "1") == 0) {
            ui_section("STANDARD ATM | PROBLEM 6");

            if (!banking_menu(&standard))
                break;
        }
        else if (strcmp(choice, "2") == 0) {
            if (!approved_recovery_clear()) {
                puts("STOP: Unresolved journal record. Advanced banking disabled until reconciliation.");
                continue;
            }
            advanced_mode(accounts);
        }
        else if (strcmp(choice, "3") == 0) {
            if (admin_login())
                admin_menu(accounts);
        }
        else if (strcmp(choice, "4") == 0) {
            if (admin_login() && demo_reset(accounts)) {
                standard.balance_paise = 5000000;
                puts("Demo accounts and standard ATM restored.");
            }
        }
        else if (strcmp(choice, "5") == 0) {
            break;
        }
        else {
            puts("Invalid option.");
        }
    }

    puts("Thank you for using VaultX.");
    return 0;
}
