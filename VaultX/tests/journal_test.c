
#include "journal.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    Journal *journal = malloc(sizeof(*journal));

    if (!journal) {
        puts("Memory allocation failed.");
        return 1;
    }

    int loaded = journal_load(journal);

    if (loaded < 0) {
        puts("ERROR: Could not load journal.");
        free(journal);
        return 1;
    }

    /* Use a unique ID for this isolated test. */
    int id = 1001;

    while (id < 2000000000) {
        int exists = 0;

        for (int i = 0; i < journal->count; ++i) {
            if (journal->records[i].transaction_id == id)
                exists = 1;
        }

        if (!exists)
            break;

        ++id;
    }

    JournalRecord record = {
        id,
        100001,
        100002,
        2500000,
        5000000,
        7500000,
        JOURNAL_PREPARED
    };

    if (!journal_add(journal, &record)) {
        puts("ERROR: Could not add journal record.");
        free(journal);
        return 1;
    }

    if (!journal_save(journal)) {
        puts("ERROR: Could not save journal.");
        free(journal);
        return 1;
    }

    printf("Created journal transaction: %d\n", id);

    if (journal_add(journal, &record)) {
        puts("ERROR: Duplicate ID accepted.");
        free(journal);
        return 1;
    }

    puts("Duplicate ID correctly rejected.");

    if (!journal_set_status(
            journal, id, JOURNAL_COMMITTED)) {
        puts("ERROR: Commit transition failed.");
        free(journal);
        return 1;
    }

    if (!journal_save(journal)) {
        puts("ERROR: Could not save commit.");
        free(journal);
        return 1;
    }

    Journal *reloaded = malloc(sizeof(*reloaded));

    if (!reloaded) {
        free(journal);
        return 1;
    }

    if (journal_load(reloaded) != 1) {
        puts("ERROR: Could not reload journal.");
        free(reloaded);
        free(journal);
        return 1;
    }

    int verified = 0;

    for (int i = 0; i < reloaded->count; ++i) {
        if (reloaded->records[i].transaction_id == id &&
            reloaded->records[i].status == JOURNAL_COMMITTED)
            verified = 1;
    }

    journal_display(reloaded);

    puts(verified
        ? "\nALL JOURNAL TESTS PASSED"
        : "\nJOURNAL TEST FAILED");

    free(reloaded);
    free(journal);

    return verified ? 0 : 1;
}
