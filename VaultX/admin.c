#include "ui.h"

#include "admin.h"
#include "pending.h"
#include "approved_execute.h"
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define DEMO_ADMIN_USER "vaultx_admin"
#define DEMO_ADMIN_PIN "9876"

static int admin_read_line(char *buffer, size_t size) {
    if (!fgets(buffer, (int)size, stdin))
        return 0;

    size_t length = strlen(buffer);

    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
        return 1;
    }

    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}

    return 0;
}

int admin_login(void) {
    char username[64];
    char pin[32];

    for (int attempt = 1;
         attempt <= ADMIN_MAX_ATTEMPTS;
         attempt++) {

        ui_section("ADMIN LOGIN");

        printf("Username: ");
        if (!admin_read_line(username, sizeof username))
            return 0;

        printf("Demo Admin PIN: ");
        if (!admin_read_line(pin, sizeof pin))
            return 0;

        if (strcmp(username, DEMO_ADMIN_USER) == 0 &&
            strcmp(pin, DEMO_ADMIN_PIN) == 0) {

            puts("\nAdministrator authentication successful.");
            return 1;
        }

        printf("Invalid credentials. Attempts remaining: %d\n",
               ADMIN_MAX_ATTEMPTS - attempt);
    }

    puts("Administrator login denied.");
    return 0;
}

void admin_menu(BankAccount accounts[MAX_ACCOUNTS]) {
    PendingManager manager;

    int loaded = pending_load(&manager);

    if (loaded < 0) {
        puts("ERROR: Pending transaction records could not be loaded.");
        return;
    }

    char choice[32];

    for (;;) {
        ui_title("VAULTX SENTINEL | ADMIN", "Transaction review and execution");
        puts("1. View transaction review queue");
        puts("2. View pending transaction count");
        puts("3. Approve pending request");
        puts("4. Reject pending request");
        puts("5. Execute an approved transfer");
        puts("6. Logout");
        printf("Choose an option: ");

        if (!admin_read_line(choice, sizeof choice))
            return;

        if (strcmp(choice, "1") == 0) {
            pending_display(&manager);
        }
        else if (strcmp(choice, "2") == 0) {
            int pending_count = 0;

            for (int i = 0; i < manager.count; i++) {
                if (manager.items[i].status == PENDING_REVIEW)
                    pending_count++;
            }

            printf("Transactions awaiting review: %d\n",
                   pending_count);
        }
        
else if (strcmp(choice, "3") == 0 ||
         strcmp(choice, "4") == 0) {

    char input[32];
    char *end;

    int approve = strcmp(choice, "3") == 0;

    pending_display(&manager);

    printf("\nEnter transaction ID: ");

    if (!admin_read_line(input, sizeof input))
        return;

    errno = 0;
    long id = strtol(input, &end, 10);

    if (errno != 0 || end == input ||
        *end != '\0' || id <= 0 || id > INT_MAX) {
        puts("Invalid transaction ID.");
        continue;
    }

    /*
     * Change the status in a temporary copy.
     * Save first, then update the live manager.
     */
    PendingManager updated = manager;

    PendingStatus status = approve
        ? PENDING_APPROVED
        : PENDING_REJECTED;

    if (!pending_set_status(&updated, (int)id, status)) {
        puts("Request not found or already reviewed.");
        continue;
    }

    if (!pending_save(&updated)) {
        puts("ERROR: Failed to save review decision.");
        puts("Check storage before retrying.");
        continue;
    }

    manager = updated;

    puts(approve
        ? "Request approved (status only)."
        : "Request rejected.");

    puts("No account balances were modified.");
}
else if (strcmp(choice, "5") == 0) {
    char input[32], *end;
    printf("Approved transfer request ID: ");
    if (!admin_read_line(input, sizeof input)) return;
    errno = 0;
    long id = strtol(input, &end, 10);
    if (errno || end == input || *end || id <= 0 || id > INT_MAX) {
        puts("Invalid ID."); continue;
    }
    PendingTransaction *request = NULL;
    for (int i = 0; i < manager.count; ++i)
        if (manager.items[i].id == (int)id) request = &manager.items[i];
    if (!request) { puts("Request not found."); continue; }
    approved_execute(accounts, request);
}
else if (strcmp(choice, "6") == 0) {
    puts("Administrator logged out.");
    return;
}
    }
}
