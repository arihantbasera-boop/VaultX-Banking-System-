
#include "journal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>

void journal_init(Journal *journal) {
    if (journal != NULL)
        memset(journal, 0, sizeof(*journal));
}

static int valid_record(const JournalRecord *r) {
    if (!r)
        return 0;

    if (r->transaction_id <= 0 ||
        r->from_account <= 0 ||
        r->to_account <= 0 ||
        r->from_account == r->to_account ||
        r->amount_paise <= 0 ||
        r->sender_before < r->amount_paise ||
        r->receiver_before < 0 ||
        r->receiver_before > INT64_MAX - r->amount_paise)
        return 0;

    return r->status >= JOURNAL_PREPARED &&
           r->status <= JOURNAL_RECOVERY_REQUIRED;
}

int journal_add(Journal *journal,
                const JournalRecord *record) {
    if (!journal || !valid_record(record) ||
        journal->count < 0 ||
        journal->count >= JOURNAL_MAX_RECORDS)
        return 0;

    for (int i = 0; i < journal->count; ++i) {
        if (journal->records[i].transaction_id ==
            record->transaction_id)
            return 0;
    }

    journal->records[journal->count++] = *record;
    return 1;
}

int journal_set_status(Journal *journal,
                       int transaction_id,
                       JournalStatus status) {
    if (!journal || transaction_id <= 0 ||
        journal->count < 0 ||
        journal->count > JOURNAL_MAX_RECORDS)
        return 0;

    for (int i = 0; i < journal->count; ++i) {
        JournalRecord *r = &journal->records[i];

        if (r->transaction_id != transaction_id)
            continue;

        if (r->status == JOURNAL_PREPARED &&
            (status == JOURNAL_COMMITTED ||
             status == JOURNAL_RECOVERY_REQUIRED)) {
            r->status = status;
            return 1;
        }

        if (r->status == JOURNAL_RECOVERY_REQUIRED &&
            status == JOURNAL_COMMITTED) {
            r->status = status;
            return 1;
        }

        return 0;
    }

    return 0;
}

static int parse_number(const char **cursor,
                        int64_t *value) {
    char *end;
    intmax_t number;

    while (**cursor == ' ' || **cursor == '\t')
        ++(*cursor);

    errno = 0;
    number = strtoimax(*cursor, &end, 10);

    if (end == *cursor || errno == ERANGE ||
        number < INT64_MIN || number > INT64_MAX)
        return 0;

    if (*end != '\0' &&
        !isspace((unsigned char)*end))
        return 0;

    *value = (int64_t)number;
    *cursor = end;
    return 1;
}

static int parse_line(const char *line,
                      int64_t *fields,
                      int count) {
    const char *p = line;

    for (int i = 0; i < count; ++i) {
        if (!parse_number(&p, &fields[i]))
            return 0;
    }

    while (isspace((unsigned char)*p))
        ++p;

    return *p == '\0';
}

int journal_save(const Journal *journal) {
    if (!journal || journal->count < 0 ||
        journal->count > JOURNAL_MAX_RECORDS)
        return 0;

    FILE *f = fopen(JOURNAL_FILE ".tmp", "w");

    if (!f)
        return 0;

    int ok = fprintf(f, "%d\n", journal->count) > 0;

    for (int i = 0; i < journal->count; ++i) {
        const JournalRecord *r = &journal->records[i];

        if (!valid_record(r)) {
            ok = 0;
            break;
        }

        if (fprintf(f,
            "%d %d %d %" PRId64 " %" PRId64
            " %" PRId64 " %d\n",
            r->transaction_id,
            r->from_account,
            r->to_account,
            r->amount_paise,
            r->sender_before,
            r->receiver_before,
            (int)r->status) < 0) {
            ok = 0;
            break;
        }
    }

    if (fclose(f) != 0)
        ok = 0;

    if (!ok) {
        remove(JOURNAL_FILE ".tmp");
        return 0;
    }

    /*
     * Educational backup-and-replace approach.
     * This is not a fully atomic durable commit.
     */
    remove(JOURNAL_FILE ".bak");

    if (rename(JOURNAL_FILE,
               JOURNAL_FILE ".bak") != 0) {
        FILE *old = fopen(JOURNAL_FILE, "r");

        if (old) {
            fclose(old);
            remove(JOURNAL_FILE ".tmp");
            return 0;
        }
    }

    if (rename(JOURNAL_FILE ".tmp",
               JOURNAL_FILE) != 0) {
        rename(JOURNAL_FILE ".bak",
               JOURNAL_FILE);
        return 0;
    }

    return 1;
}

int journal_load(Journal *journal) {
    if (!journal)
        return -1;

    FILE *f = fopen(JOURNAL_FILE, "r");

    if (!f) {
        if (errno == ENOENT) {
            journal_init(journal);
            return 0;
        }
        return -1;
    }

    /* Allocate on heap to avoid a large stack object. */
    Journal *temp = malloc(sizeof(*temp));

    if (!temp) {
        fclose(f);
        return -1;
    }

    journal_init(temp);

    char line[256];
    int64_t fields[7];

    if (!fgets(line, sizeof line, f) ||
        !strchr(line, '\n') ||
        !parse_line(line, fields, 1) ||
        fields[0] < 0 ||
        fields[0] > JOURNAL_MAX_RECORDS) {
        free(temp);
        fclose(f);
        return -1;
    }

    int expected = (int)fields[0];

    for (int i = 0; i < expected; ++i) {
        if (!fgets(line, sizeof line, f) ||
            !strchr(line, '\n') ||
            !parse_line(line, fields, 7)) {
            free(temp);
            fclose(f);
            return -1;
        }

        if (fields[0] <= 0 || fields[0] > INT_MAX ||
            fields[1] <= 0 || fields[1] > INT_MAX ||
            fields[2] <= 0 || fields[2] > INT_MAX ||
            fields[6] < JOURNAL_PREPARED ||
            fields[6] > JOURNAL_RECOVERY_REQUIRED) {
            free(temp);
            fclose(f);
            return -1;
        }

        JournalRecord r = {
            (int)fields[0],
            (int)fields[1],
            (int)fields[2],
            fields[3],
            fields[4],
            fields[5],
            (JournalStatus)fields[6]
        };

        if (!journal_add(temp, &r)) {
            free(temp);
            fclose(f);
            return -1;
        }
    }

    int ch;
    while ((ch = fgetc(f)) != EOF) {
        if (!isspace((unsigned char)ch)) {
            free(temp);
            fclose(f);
            return -1;
        }
    }

    if (ferror(f) || fclose(f) != 0) {
        free(temp);
        return -1;
    }

    *journal = *temp;
    free(temp);
    return 1;
}

void journal_display(const Journal *journal) {
    if (!journal)
        return;

    puts("\n========== VAULTX JOURNAL ==========");

    if (journal->count == 0) {
        puts("No journal records.");
        return;
    }

    for (int i = 0; i < journal->count; ++i) {
        const JournalRecord *r = &journal->records[i];

        const char *status =
            r->status == JOURNAL_PREPARED ? "PREPARED" :
            r->status == JOURNAL_COMMITTED ? "COMMITTED" :
            "RECOVERY REQUIRED";

        printf("\nTransaction ID: %d\n", r->transaction_id);
        printf("From: %d  To: %d\n",
               r->from_account, r->to_account);
        printf("Amount (paise): %" PRId64 "\n",
               r->amount_paise);
        printf("Status: %s\n", status);
    }
}
