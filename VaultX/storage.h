#ifndef STORAGE_H
#define STORAGE_H
#include "accounts.h"
#include <stdint.h>
int storage_load(BankAccount accounts[MAX_ACCOUNTS]);
int storage_save(const BankAccount accounts[MAX_ACCOUNTS]);
int storage_log(int account_number, const char *type, int64_t amount, int64_t balance);
void storage_history(int account_number);
#endif

