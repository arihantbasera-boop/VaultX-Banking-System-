
#ifndef ADMIN_H
#define ADMIN_H

#include "accounts.h"
#define ADMIN_MAX_ATTEMPTS 3

/* Educational demo authentication only. */
int admin_login(void);

/* Display administrator review menu. */
void admin_menu(BankAccount accounts[MAX_ACCOUNTS]);

#endif
