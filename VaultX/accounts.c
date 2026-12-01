#include "accounts.h"
#include <string.h>
void accounts_initialize(BankAccount accounts[MAX_ACCOUNTS]) {
    const BankAccount demo[MAX_ACCOUNTS] = {
        {100001, "Demo Student", 5000000, "1234", 0, 0},
        {100002, "Demo Faculty", 7500000, "2468", 0, 0},
        {100003, "Demo Admin", 10000000, "4321", 0, 0}
    };
    memcpy(accounts, demo, sizeof demo);
}
BankAccount *accounts_find(BankAccount accounts[MAX_ACCOUNTS], int number) {
    for (size_t i = 0; i < MAX_ACCOUNTS; i++)
        if (accounts[i].account_number == number) return &accounts[i];
    return NULL;
}
int accounts_authenticate(BankAccount *account, const char *pin) {
    if (!account || !pin || account->locked) return 0;
    if (strcmp(account->demo_pin, pin) == 0) {
        account->failed_attempts = 0;
        return 1;
    }
    if (++account->failed_attempts >= MAX_FAILED_ATTEMPTS) account->locked = 1;
    return 0;
}
