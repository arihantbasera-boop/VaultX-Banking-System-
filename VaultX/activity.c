
#include "activity.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>

#define ACTIVITY_FILE "vaultx_transactions.csv"
#define ACTIVITY_LINE_SIZE 512

static int parse_number(
    const char **cursor,
    int64_t *value,
    char delimiter
) {
    char *end;
    intmax_t number;

    while (**cursor == ' ' || **cursor == '\t')
        ++(*cursor);

    errno = 0;
    number = strtoimax(*cursor, &end, 10);

    if (end == *cursor || errno == ERANGE ||
        number < INT64_MIN || number > INT64_MAX)
        return 0;

    if (delimiter == '\0') {
        while (*end == ' ' || *end == '\t' ||
               *end == '\r')
            ++end;

        if (*end != '\0' && *end != '\n')
            return 0;
    } else {
        if (*end != delimiter)
            return 0;
        ++end;
    }

    *value = (int64_t)number;
    *cursor = end;

    return 1;
}

static int parse_transaction(
    const char *line,
    int64_t *timestamp,
    int64_t *account,
    char type[32],
    int64_t *amount,
    int64_t *balance
) {
    const char *p = line;

    if (!parse_number(&p, timestamp, ',') ||
        !parse_number(&p, account, ','))
        return 0;

    const char *start = p;

    while (*p && *p != ',' && *p != '\n')
        ++p;

    size_t length = (size_t)(p - start);

    if (*p != ',' || length == 0 || length >= 32)
        return 0;

    memcpy(type, start, length);
    type[length] = '\0';
    ++p;

    if (!parse_number(&p, amount, ',') ||
        !parse_number(&p, balance, '\0'))
        return 0;

    return 1;
}

int activity_count_recent(
    int account_number,
    time_t current_time,
    int window_seconds
) {
    if (account_number <= 0 ||
        window_seconds <= 0 ||
        current_time == (time_t)-1)
        return -1;

    FILE *f = fopen(ACTIVITY_FILE, "r");

    if (!f) {
        if (errno == ENOENT)
            return 0;

        return -1;
    }

    char line[ACTIVITY_LINE_SIZE];
    int count = 0;

    while (fgets(line, sizeof line, f)) {
        int64_t timestamp, account, amount, balance;
        char type[32];

        if (!strchr(line, '\n') && !feof(f)) {
            fclose(f);
            return -1;
        }

        if (!parse_transaction(
                line,
                &timestamp,
                &account,
                type,
                &amount,
                &balance)) {
            fclose(f);
            return -1;
        }

        if (timestamp < 0 ||
            account <= 0 ||
            amount < 0 ||
            balance < 0) {
            fclose(f);
            return -1;
        }

        /*
         * Count only outgoing operations.
         * TRANSFER_IN is excluded so incoming
         * transfers don't increase the score.
         */
        int outgoing =
            strcmp(type, "WITHDRAW") == 0 ||
            strcmp(type, "TRANSFER_OUT") == 0;

        int64_t now = (int64_t)current_time;

        if (outgoing &&
            account == account_number &&
            timestamp <= now &&
            now - timestamp <= window_seconds) {

            if (count == INT_MAX) {
                fclose(f);
                return -1;
            }

            count++;
        }
    }

    if (ferror(f)) {
        fclose(f);
        return -1;
    }

    if (fclose(f) != 0)
        return -1;

    return count;
}

