
#include "storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include <ctype.h>
#include <limits.h>
#include <time.h>

/* Parse a 64-bit integer without scanf. */
static int read_integer(const char **p, int64_t *out, char separator) {
    char *end;
    intmax_t number;

    while (**p == ' ' || **p == '\t')
        ++(*p);

    errno = 0;
    number = strtoimax(*p, &end, 10);

    if (end == *p || errno == ERANGE ||
        number < INT64_MIN || number > INT64_MAX)
        return 0;

    if (separator == ' ') {
        if (*end != ' ' && *end != '\t')
            return 0;
        while (*end == ' ' || *end == '\t')
            ++end;
    } else if (separator == '\0') {
        while (*end == ' ' || *end == '\t' || *end == '\r')
            ++end;
        if (*end != '\0' && *end != '\n')
            return 0;
    } else {
        if (*end != separator)
            return 0;
        ++end;
    }

    *out = (int64_t)number;
    *p = end;
    return 1;
}

/* Load saved account balances and lock states. */
int storage_load(BankAccount accounts[MAX_ACCOUNTS]) {
    FILE *f = fopen("vaultx_accounts.txt", "r");
    BankAccount temp[MAX_ACCOUNTS];
    char line[256];

    if (!f)
        return errno == ENOENT ? 0 : -1;

    for (int i = 0; i < MAX_ACCOUNTS; ++i) {
        const char *p;
        int64_t id, balance, failures, locked;

        if (!fgets(line, sizeof line, f)) {
            fclose(f);
            return -1;
        }

        if (!strchr(line, '\n') && !feof(f)) {
            fclose(f);
            return -1;
        }

        p = line;

        if (!read_integer(&p, &id, ' ') ||
            !read_integer(&p, &balance, ' ') ||
            !read_integer(&p, &failures, ' ') ||
            !read_integer(&p, &locked, '\0') ||
            id != accounts[i].account_number ||
            balance < 0 ||
            failures < 0 ||
            failures > MAX_FAILED_ATTEMPTS ||
            (locked != 0 && locked != 1)) {

            fclose(f);
            return -1;
        }

        temp[i] = accounts[i];
        temp[i].balance_paise = balance;
        temp[i].failed_attempts = (int)failures;
        temp[i].locked = (int)locked;
    }

    int ch;
    while ((ch = fgetc(f)) != EOF) {
        if (!isspace((unsigned char)ch)) {
            fclose(f);
            return -1;
        }
    }

    if (ferror(f)) {
        fclose(f);
        return -1;
    }

    if (fclose(f) != 0)
        return -1;

    memcpy(accounts, temp, sizeof temp);
    return 1;
}

/* Save account records using a temporary file. */
int storage_save(const BankAccount accounts[MAX_ACCOUNTS]) {
    FILE *f = fopen("vaultx_accounts.tmp", "w");
    int ok = 1;

    if (!f)
        return 0;

    for (int i = 0; i < MAX_ACCOUNTS; ++i) {
        if (fprintf(f, "%d %" PRId64 " %d %d\n",
                    accounts[i].account_number,
                    accounts[i].balance_paise,
                    accounts[i].failed_attempts,
                    accounts[i].locked) < 0) {
            ok = 0;
        }
    }

    if (fclose(f) != 0)
        ok = 0;

    if (!ok) {
        remove("vaultx_accounts.tmp");
        return 0;
    }

    remove("vaultx_accounts.bak");

    if (rename("vaultx_accounts.txt",
               "vaultx_accounts.bak") != 0) {
        FILE *old = fopen("vaultx_accounts.txt", "r");

        if (old) {
            fclose(old);
            remove("vaultx_accounts.tmp");
            return 0;
        }
    }

    if (rename("vaultx_accounts.tmp",
               "vaultx_accounts.txt") != 0) {
        rename("vaultx_accounts.bak",
               "vaultx_accounts.txt");
        return 0;
    }

    return 1;
}

/* Append a transaction to the CSV history. */
int storage_log(int account_number,
                const char *type,
                int64_t amount,
                int64_t balance) {

    FILE *f = fopen("vaultx_transactions.csv", "a");
    int ok;

    if (!f)
        return 0;

    ok = fprintf(f, "%jd,%d,%s,%" PRId64 ",%" PRId64 "\n",
                 (intmax_t)time(NULL),
                 account_number,
                 type,
                 amount,
                 balance) > 0;

    if (fclose(f) != 0)
        ok = 0;

    return ok;
}

/* Display transaction history for one account. */
void storage_history(int account_number) {
    FILE *f = fopen("vaultx_transactions.csv", "r");
    char line[256];
    char type[32];
    int found = 0;

    if (!f) {
        puts("No transaction history yet.");
        return;
    }

    puts("\nDATE (UNIX TIME) | TYPE | AMOUNT (PAISE) | BALANCE (PAISE)");

    while (fgets(line, sizeof line, f)) {
        const char *p = line;
        const char *start;
        size_t len;
        int64_t ts, id, amount, balance;

        if (!read_integer(&p, &ts, ','))
            continue;

        if (!read_integer(&p, &id, ','))
            continue;

        start = p;

        while (*p && *p != ',' && *p != '\n')
            ++p;

        len = (size_t)(p - start);

        if (*p != ',' || len == 0 ||
            len >= sizeof type)
            continue;

        memcpy(type, start, len);
        type[len] = '\0';
        ++p;

        if (!read_integer(&p, &amount, ',') ||
            !read_integer(&p, &balance, '\0'))
            continue;

        if (id == account_number &&
            amount >= 0 && balance >= 0) {

            printf("%" PRId64 " | %s | %" PRId64 " | %" PRId64 "\n",
                   ts, type, amount, balance);

            found = 1;
        }
    }

    if (!found)
        puts("No transactions for this account.");

    fclose(f);
}
