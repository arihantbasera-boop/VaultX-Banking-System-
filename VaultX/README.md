# VaultX — C Banking & Fraud Monitoring Simulator

**Mini-hackathon project | Problem 6: ATM Simulation | Version 1 (C-only)**

VaultX is an educational command-line banking simulator written in C11. The **Standard ATM** mode implements the assigned single-account problem; **Advanced Banking** adds demo accounts, persistent balances, transfers, rule-based fraud monitoring, and administrator review.

## Features

- **Standard ATM:** balance inquiry, deposit, withdrawal, validation of invalid amounts/insufficient funds, updated balance, exit.
- **Advanced Banking:** three fictional accounts, PIN authentication, transaction history, account-to-account transfers, file persistence.
- **VaultX Sentinel 2.0:** explainable risk scoring using amount, recent outgoing activity, and login-attempt indicators. Decisions include approval, additional verification, pending review, and blocking.
- **Admin console:** view and review requests; execute an approved *transfer* through a journal-backed execution path.
- **Demo reset:** admin-confirmed reset with backups, subject to journal safety checks.
- **Terminal UI:** colored headings when supported; fallback without colors.

## Build and run (Windows PowerShell)

Open a terminal **in the folder containing `main.c`**:

```powershell
gcc -std=c11 -Wall -Wextra -pedantic main.c banking.c accounts.c storage.c transfers.c fraud.c pending.c review_engine.c activity.c admin.c approved_execute.c executor.c coordinator.c journal.c transaction_apply.c demo_reset.c -o vaultx.exe
.\vaultx.exe
```

For Linux/macOS replace `-o vaultx.exe` with `-o vaultx` and run `./vaultx`.

Alternatively, run `make` on a system with Make installed.

## Demo flow

1. Choose **Standard ATM** and show all mandatory Problem 6 operations.
2. Choose **Advanced Banking** to demonstrate PIN login, balance, history, and transfers.
3. Show Sentinel risk assessment on a transfer or withdrawal.
4. Choose **Administrator console** to review pending requests and execute an approved transfer, if appropriate test data exists.
5. Restart to demonstrate persistence. Demonstrate reset **only in a disposable copy** of the project.

The demo account credentials and admin credentials are intentionally hardcoded in the educational source; inspect `accounts.c` and `admin.c` for the current demo values. **Never reuse these credentials for real accounts.**

## Design

See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) and [`docs/DEMO_SCRIPT.md`](docs/DEMO_SCRIPT.md). `CHECKPOINTS.md` records verified development milestones and remaining limitations. Standalone learning tests are retained under `tests/` and are **not** linked into the main application.

## Data and GitHub hygiene

Runtime data files (`vaultx_accounts.txt`, `vaultx_transactions.csv`, `vaultx_pending.txt`, `vaultx_journal.txt`), temporary/backups, object files, and executables are excluded by `.gitignore`. They are created in the **current working directory**, so run the program from its project folder. Do not commit actual account records.

## Limitations — important

**This is not production banking software.** Demo PINs are hardcoded, file storage is not encrypted, no multi-process locking is implemented, and independent journal/account/history file writes are **not a fully atomic transaction**. A crash at certain points can leave an unresolved journal requiring manual reconciliation. An `APPROVED` request status alone does not imply money moved. Some additional-verification cases are held without a customer verification flow. The web frontend (Version 2) is **not included**.
