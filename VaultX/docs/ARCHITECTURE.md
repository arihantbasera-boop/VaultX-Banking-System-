# Architecture — VaultX Version 1

```text
main.c / ui.h
  |-- Standard ATM: banking.c
  |-- Advanced Banking: accounts.c, banking.c, transfers.c
  |       |-- storage.c (account snapshots + CSV history)
  |       |-- review_engine.c -> fraud.c + activity.c
  |       `-- pending.c (review queue)
  `-- Admin: admin.c -> pending.c
          `-- approved_execute.c
                 |-- executor.c (validation)
                 |-- coordinator.c -> journal.c (PREPARED intent)
                 |-- transaction_apply.c (in-memory debit/credit)
                 `-- storage.c + journal.c (separate persistence writes)
```

Supporting educational modules: `execution.c` (state transition model), `recovery.c` (balance comparison analyzer). These are not a substitute for a complete automated crash-recovery protocol.

## Data flow and safeguards

- Monetary values use integer paise (`int64_t`) rather than floating-point currency.
- Transfers validate sender, recipient, balance and overflow.
- Fraud monitoring checks a transaction before normal execution; high-risk requests may enter the pending queue.
- Admin execution validates approval, checks the journal for duplicate IDs, saves a PREPARED record, updates both balances, and records a COMMITTED journal status.
- An unresolved journal blocks further sensitive operations rather than retrying blindly.

## Known reliability boundaries

- Account and journal persistence are separate file operations, not a single atomic durable commit.
- The history CSV can lag committed balances after a write failure.
- Journal reconciliation is manual when the outcome is uncertain.
- Running multiple processes on the same data directory is unsupported.
- `APPROVED`, `COMMITTED`, and `PENDING` are distinct statuses; approval alone never proves execution.
