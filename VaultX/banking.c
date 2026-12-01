#include "banking.h"
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <limits.h>
int deposit(Account *account, int64_t amount) {
    if (!account || amount <= 0 || amount > INT64_MAX - account->balance_paise) return 0;
    account->balance_paise += amount;
    return 1;
}
int withdraw(Account *account, int64_t amount) {
    if (!account || amount <= 0 || amount > account->balance_paise) return 0;
    account->balance_paise -= amount;
    return 1;
}
void print_money(int64_t paise) {
    printf("Rs. %" PRId64 ".%02" PRId64, paise / 100, paise % 100);
}
