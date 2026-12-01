#ifndef BANKING_H
#define BANKING_H
#include <stdint.h>
typedef struct { int64_t balance_paise; } Account;
int deposit(Account *account, int64_t amount);
int withdraw(Account *account, int64_t amount);
void print_money(int64_t paise);
#endif
