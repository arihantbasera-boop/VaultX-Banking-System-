#include "approved_execute.h"
#include "journal.h"
#include "coordinator.h"
#include "transaction_apply.h"
#include "storage.h"
#include <stdio.h>
#include <stdlib.h>

/* Fail closed: never retry an uncertain operation automatically. */
static int unresolved(const Journal *j) {
    for (int i = 0; i < j->count; ++i)
        if (j->records[i].status != JOURNAL_COMMITTED) return 1;
    return 0;
}

int approved_recovery_clear(void) {
    Journal *j = malloc(sizeof *j);
    if (!j) return 0;
    int status = journal_load(j);
    int safe = status >= 0 && !unresolved(j);
    free(j);
    return safe;
}

int approved_execute(BankAccount accounts[MAX_ACCOUNTS], const PendingTransaction *request) {
    Journal *j = malloc(sizeof *j);
    if (!j) { puts("Cannot allocate journal."); return 0; }
    if (journal_load(j) < 0 || unresolved(j)) {
        puts("STOP: Journal is invalid or has an unresolved execution. Manual reconciliation required.");
        free(j);
        return 0;
    }
    if (!request || request->type != PENDING_TRANSFER || request->status != PENDING_APPROVED) {
        puts("Only approved transfer requests can be executed.");
        free(j);
        return 0;
    }
    CoordinatorResult prepared = coordinator_prepare(request, accounts, j);
    if (prepared != COORDINATOR_READY) {
        puts(coordinator_result_text(prepared));
        free(j);
        return 0;
    }
    JournalRecord *r = NULL;
    for (int i = 0; i < j->count; ++i)
        if (j->records[i].transaction_id == request->id) r = &j->records[i];
    BankAccount *from = accounts_find(accounts, request->from_account);
    BankAccount *to = accounts_find(accounts, request->to_account);
    if (!r || !from || !to) {
        puts("STOP: Prepared journal cannot be matched to accounts.");
        free(j);
        return 0;
    }
    int64_t sender_before = from->balance_paise;
    int64_t receiver_before = to->balance_paise;
    ApplyResult applied = transaction_apply(r, &from->balance_paise, &to->balance_paise);
    if (applied != APPLY_SUCCESS) {
        puts("STOP: Prepared operation could not be applied; manual reconciliation required.");
        free(j);
        return 0;
    }
    /* In-memory status COMMITTED; disk journal still PREPARED. */
    if (!storage_save(accounts)) {
        from->balance_paise = sender_before;
        to->balance_paise = receiver_before;
        puts("STOP: Account save failed; journal remains PREPARED. Manual reconciliation required.");
        free(j);
        return 0;
    }
    if (!journal_save(j)) {
        puts("STOP: Balances saved, journal commit failed. DO NOT RETRY. Manual reconciliation required.");
        free(j);
        return 0;
    }
    int a = storage_log(from->account_number, "TRANSFER_OUT", request->amount_paise, from->balance_paise);
    int b = storage_log(to->account_number, "TRANSFER_IN", request->amount_paise, to->balance_paise);
    if (!a || !b) puts("WARNING: Balances committed but transaction CSV history is incomplete.");
    printf("Transfer request #%d executed; journal COMMITTED.\n", request->id);
    free(j);
    return 1;
}
