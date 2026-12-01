
#include "pending.h"

#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <limits.h>
#include <errno.h>
#include <stdlib.h>
#include <stdint.h>
#include <ctype.h>
void pending_init(PendingManager *manager) {
    if (!manager)
        return;

    memset(manager, 0, sizeof(*manager));
    manager->next_id = 1;
}

int pending_add(
    PendingManager *manager,
    int from,
    int to,
    int64_t amount,
    int risk,
    PendingType type
) {
    if (!manager ||
        manager->count < 0 ||
        manager->count >= MAX_PENDING ||
        manager->next_id <= 0 ||
        manager->next_id == INT_MAX ||
        from <= 0 ||
        amount <= 0 ||
        risk < 0 || risk > 100 ||
        (type != PENDING_TRANSFER &&
         type != PENDING_WITHDRAWAL))
        return -1;

    if (type == PENDING_TRANSFER &&
        (to <= 0 || to == from))
        return -1;

    if (type == PENDING_WITHDRAWAL && to != 0)
        return -1;

    PendingTransaction *tx =
        &manager->items[manager->count];

    tx->id = manager->next_id;
    tx->from_account = from;
    tx->to_account = to;
    tx->amount_paise = amount;
    tx->risk_score = risk;
    tx->type = type;
    tx->status = PENDING_REVIEW;

    manager->count++;
    manager->next_id++;

    return tx->id;
}

int pending_set_status(
    PendingManager *manager,
    int id,
    PendingStatus status
) {
    if (!manager ||
        (status != PENDING_APPROVED &&
         status != PENDING_REJECTED))
        return 0;

    for (int i = 0; i < manager->count; i++) {
        PendingTransaction *tx = &manager->items[i];

        if (tx->id == id) {
            if (tx->status != PENDING_REVIEW)
                return 0;

            tx->status = status;
            return 1;
        }
    }

    return 0;
}

void pending_display(const PendingManager *manager) {
    if (!manager || manager->count == 0) {
        puts("No pending transaction records.");
        return;
    }

    puts("\n========== VAULTX REVIEW QUEUE ==========");

    for (int i = 0; i < manager->count; i++) {
        const PendingTransaction *tx =
            &manager->items[i];

        const char *status =
            tx->status == PENDING_REVIEW ? "PENDING" :
            tx->status == PENDING_APPROVED ? "APPROVED" :
            "REJECTED";

        printf("\nTransaction ID: %d\n", tx->id);
        printf("From Account : %d\n", tx->from_account);
        printf("To Account   : %d\n", tx->to_account);
        printf("Type         : %s\n",
               tx->type == PENDING_TRANSFER ?
               "TRANSFER" : "WITHDRAWAL");

        printf("Amount       : Rs. %" PRId64 ".%02" PRId64 "\n",
               tx->amount_paise / 100,
               tx->amount_paise % 100);

        printf("Risk Score   : %d/100\n", tx->risk_score);
        printf("Status       : %s\n", status);
    }
}

int pending_save(const PendingManager *manager) {
    if (!manager ||
        manager->count < 0 ||
        manager->count > MAX_PENDING)
        return 0;

    FILE *f = fopen(PENDING_FILE ".tmp", "w");

    if (!f)
        return 0;

    int ok = fprintf(f, "%d %d\n",
                     manager->count,
                     manager->next_id) > 0;

    for (int i = 0; i < manager->count; i++) {
        const PendingTransaction *tx =
            &manager->items[i];

        if (fprintf(
            f,
            "%d %d %d %" PRId64 " %d %d %d\n",
            tx->id,
            tx->from_account,
            tx->to_account,
            tx->amount_paise,
            tx->risk_score,
            (int)tx->type,
            (int)tx->status
        ) < 0) {
            ok = 0;
        }
    }

    if (fclose(f) != 0)
        ok = 0;

    if (!ok) {
        remove(PENDING_FILE ".tmp");
        return 0;
    }

    /*
     * Educational file replacement.
     * Not yet guaranteed crash-safe.
     */
    remove(PENDING_FILE ".bak");

    if (rename(PENDING_FILE, PENDING_FILE ".bak") != 0) {
        FILE *old = fopen(PENDING_FILE, "r");

        if (old) {
            fclose(old);
            remove(PENDING_FILE ".tmp");
            return 0;
        }
    }

    if (rename(PENDING_FILE ".tmp", PENDING_FILE) != 0) {
        rename(PENDING_FILE ".bak", PENDING_FILE);
        return 0;
    }

    return 1;
}

/* Portable 64-bit integer parser */
static int parse_int64(const char **p, int64_t *value) {
    char *end;
    intmax_t number;

    while (isspace((unsigned char)**p))
        ++(*p);

    if (**p == '\0')
        return 0;

    errno = 0;
    number = strtoimax(*p, &end, 10);

    if (end == *p || errno == ERANGE ||
        number < INT64_MIN || number > INT64_MAX)
        return 0;

    if (*end != '\0' &&
        !isspace((unsigned char)*end))
        return 0;

    *value = (int64_t)number;
    *p = end;

    return 1;
}

int pending_load(PendingManager *manager) {
    if (!manager)
        return -1;

    FILE *f = fopen(PENDING_FILE, "r");

    if (!f) {
        if (errno == ENOENT) {
            pending_init(manager);
            return 0;
        }
        return -1;
    }

    PendingManager temp;
    pending_init(&temp);

    char line[256];
    int64_t count, next_id;

    if (!fgets(line, sizeof line, f)) {
        fclose(f);
        return -1;
    }

    const char *p = line;

    if (!parse_int64(&p, &count) ||
        !parse_int64(&p, &next_id) ||
        count < 0 || count > MAX_PENDING ||
        next_id <= 0 || next_id > INT_MAX) {
        fclose(f);
        return -1;
    }

    while (isspace((unsigned char)*p))
        p++;

    if (*p != '\0') {
        fclose(f);
        return -1;
    }

    temp.count = (int)count;
    temp.next_id = (int)next_id;

    int last_id = 0;

    for (int i = 0; i < temp.count; i++) {
        if (!fgets(line, sizeof line, f)) {
            fclose(f);
            return -1;
        }

        p = line;
        int64_t fields[7];

        for (int j = 0; j < 7; j++) {
            if (!parse_int64(&p, &fields[j])) {
                fclose(f);
                return -1;
            }
        }

        while (isspace((unsigned char)*p))
            p++;

        if (*p != '\0' ||
            fields[0] <= last_id ||
            fields[0] > INT_MAX ||
            fields[1] <= 0 || fields[1] > INT_MAX ||
            fields[2] < 0 || fields[2] > INT_MAX ||
            fields[3] <= 0 ||
            fields[4] < 0 || fields[4] > 100 ||
            (fields[5] != PENDING_TRANSFER &&
             fields[5] != PENDING_WITHDRAWAL) ||
            fields[6] < PENDING_REVIEW ||
            fields[6] > PENDING_REJECTED) {
            fclose(f);
            return -1;
        }

        PendingTransaction *tx = &temp.items[i];

        tx->id = (int)fields[0];
        tx->from_account = (int)fields[1];
        tx->to_account = (int)fields[2];
        tx->amount_paise = fields[3];
        tx->risk_score = (int)fields[4];
        tx->type = (PendingType)fields[5];
        tx->status = (PendingStatus)fields[6];

        if ((tx->type == PENDING_TRANSFER &&
             (tx->to_account <= 0 ||
              tx->to_account == tx->from_account)) ||
            (tx->type == PENDING_WITHDRAWAL &&
             tx->to_account != 0)) {
            fclose(f);
            return -1;
        }

        last_id = tx->id;
    }

    if (temp.next_id <= last_id) {
        fclose(f);
        return -1;
    }

    int ch;

    while ((ch = fgetc(f)) != EOF) {
        if (!isspace((unsigned char)ch)) {
            fclose(f);
            return -1;
        }
    }

    if (ferror(f)) {
        fclose(f);
        return -1;
    }

    if (fclose(f) != 0)
        return -1;

    *manager = temp;
    return 1;
}

