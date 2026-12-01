
#ifndef JOURNAL_H
#define JOURNAL_H

#include <stdint.h>

#define JOURNAL_FILE "vaultx_journal.txt"
#define JOURNAL_MAX_RECORDS 1000

typedef enum {
    JOURNAL_PREPARED = 1,
    JOURNAL_COMMITTED = 2,
    JOURNAL_RECOVERY_REQUIRED = 3
} JournalStatus;

typedef struct {
    int transaction_id;
    int from_account;
    int to_account;
    int64_t amount_paise;
    int64_t sender_before;
    int64_t receiver_before;
    JournalStatus status;
} JournalRecord;

typedef struct {
    JournalRecord records[JOURNAL_MAX_RECORDS];
    int count;
} Journal;

void journal_init(Journal *journal);

int journal_add(Journal *journal,
                const JournalRecord *record);

int journal_set_status(Journal *journal,
                       int transaction_id,
                       JournalStatus status);

int journal_save(const Journal *journal);

int journal_load(Journal *journal);

void journal_display(const Journal *journal);

#endif
