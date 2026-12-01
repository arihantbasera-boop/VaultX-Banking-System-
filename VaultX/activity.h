
#ifndef ACTIVITY_H
#define ACTIVITY_H

#include <time.h>

/*
 * Count completed outgoing transactions
 * within the specified time window.
 *
 * Returns:
 * >= 0 : transaction count
 * -1   : file or parsing error
 */
int activity_count_recent(
    int account_number,
    time_t current_time,
    int window_seconds
);

#endif
