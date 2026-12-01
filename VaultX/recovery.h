
#ifndef RECOVERY_H
#define RECOVERY_H

#include "journal.h"
#include <stdint.h>

typedef enum {
    RECOVERY_NOT_EXECUTED,
    RECOVERY_APPEARS_EXECUTED,
    RECOVERY_INCONSISTENT,
    RECOVERY_INVALID
} RecoveryResult;

RecoveryResult recovery_analyze(
    const JournalRecord *record,
    int64_t current_sender,
    int64_t current_receiver
);

const char *recovery_result_text(RecoveryResult result);

#endif
