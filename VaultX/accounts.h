#ifndef ACCOUNTS_H
#define ACCOUNTS_H
#include <stdint.h>
#include <stddef.h>
#define MAX_ACCOUNTS 3
#define MAX_FAILED_ATTEMPTS 3
typedef struct {
    int account_number;
    char holder_name[48];
    int64_t balance_paise;
    char demo_pin[8]; /* Demo only: replace with a secure verifier before production use. */
    int failed_attempts;
    int locked;
} BankAccount;
void accounts_initialize(BankAccount accounts[MAX_ACCOUNTS]);
BankAccount *accounts_find(BankAccount accounts[MAX_ACCOUNTS], int number);
int accounts_authenticate(BankAccount *account, const char *pin);
#endif
