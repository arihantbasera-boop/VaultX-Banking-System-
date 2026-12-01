#include "demo_reset.h"
#include "approved_execute.h"
#include "storage.h"
#include <stdio.h>
#include <string.h>

/* Educational demo only. Keep backups; never silently erase records. */
static const char *files[] = {
    "vaultx_accounts.txt", "vaultx_transactions.csv",
    "vaultx_pending.txt", "vaultx_journal.txt"
};

int demo_reset(BankAccount accounts[MAX_ACCOUNTS]) {
    char answer[64];
    if (!approved_recovery_clear()) {
        puts("RESET DENIED: unresolved or invalid journal. Reconcile first.");
        return 0;
    }
    puts("WARNING: This replaces current demo balances and review records.");
    puts("Existing files will be preserved with .pre_reset extensions.");
    printf("Type RESET DEMO to confirm: ");
    if (!fgets(answer, sizeof answer, stdin) ||
        strcmp(answer, "RESET DEMO\n") != 0) {
        puts("Reset cancelled.");
        return 0;
    }
    /* Do not overwrite previous backups. */
    for (size_t i = 0; i < sizeof files / sizeof files[0]; ++i) {
        char backup[128];
        snprintf(backup, sizeof backup, "%s.pre_reset", files[i]);
        FILE *check = fopen(backup, "rb");
        if (check) {
            fclose(check);
            printf("RESET DENIED: backup already exists: %s\n", backup);
            return 0;
        }
    }
    int moved[4] = {0};
    for (size_t i = 0; i < 4; ++i) {
        char backup[128];
        snprintf(backup, sizeof backup, "%s.pre_reset", files[i]);
        FILE *check = fopen(files[i], "rb");
        if (!check) continue;
        fclose(check);
        if (rename(files[i], backup) != 0) {
            puts("Reset cancelled: could not preserve all original files.");
            goto rollback;
        }
        moved[i] = 1;
    }
    BankAccount fresh[MAX_ACCOUNTS];
    accounts_initialize(fresh);
    if (!storage_save(fresh)) {
        puts("Reset cancelled: failed to create new account snapshot.");
        remove("vaultx_accounts.txt");
        goto rollback;
    }
    memcpy(accounts, fresh, sizeof fresh);
    puts("Demo data reset successfully. Previous files saved as .pre_reset.");
    return 1;
rollback:
    for (size_t i = 0; i < 4; ++i) {
        if (moved[i]) {
            char backup[128];
            snprintf(backup, sizeof backup, "%s.pre_reset", files[i]);
            if (rename(backup, files[i]) != 0)
                printf("MANUAL RESTORE REQUIRED: %s\n", backup);
        }
    }
    return 0;
}
