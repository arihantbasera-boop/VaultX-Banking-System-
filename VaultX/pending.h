
#ifndef PENDING_H
#define PENDING_H

#include <stdint.h>

#define MAX_PENDING 100
#define PENDING_FILE "vaultx_pending.txt"

typedef enum {
    PENDING_REVIEW = 0,
    PENDING_APPROVED = 1,
    PENDING_REJECTED = 2
} PendingStatus;

typedef enum {
    PENDING_TRANSFER = 1,
    PENDING_WITHDRAWAL = 2
} PendingType;

typedef struct {
    int id;
    int from_account;
    int to_account;
    int64_t amount_paise;
    int risk_score;
    PendingType type;
    PendingStatus status;
} PendingTransaction;

typedef struct {
    PendingTransaction items[MAX_PENDING];
    int count;
    int next_id;
} PendingManager;

void pending_init(PendingManager *manager);

int pending_add(
    PendingManager *manager,
    int from,
    int to,
    int64_t amount,
    int risk,
    PendingType type
);

int pending_set_status(
    PendingManager *manager,
    int id,
    PendingStatus status
);

void pending_display(const PendingManager *manager);

int pending_save(const PendingManager *manager);

int pending_load(PendingManager *manager);

#endif
