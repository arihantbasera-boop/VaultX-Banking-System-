#ifndef APPROVED_EXECUTE_H
#define APPROVED_EXECUTE_H
#include "accounts.h"
#include "pending.h"
int approved_execute(BankAccount accounts[MAX_ACCOUNTS], const PendingTransaction *request);
int approved_recovery_clear(void);
#endif
