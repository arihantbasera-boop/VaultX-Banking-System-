# Teacher demonstration — 5 minutes

1. **Introduce (30 s):** VaultX extends official Problem 6; all banking logic is C11.
2. **Mandatory ATM (60 s):** Show balance, valid deposit, valid withdrawal, rejection of excess withdrawal, and exit.
3. **Advanced banking (60 s):** Log in with a fictional demo account; show history and account transfer.
4. **Sentinel (60 s):** Explain rule-based score and that a large transfer is not automatically fraud. Demonstrate a flagged or held request using prepared demo data.
5. **Admin (60 s):** Show review queue, approval versus execution, and duplicate ID safeguard. Never claim full crash safety.
6. **Engineering (30 s):** Point to `fraud.c`, `transfers.c`, `storage.c`, `approved_execute.c`, and the checkpoint log.

## Questions to prepare for

- Why integer paise instead of `float`?
- How are insufficient funds and invalid inputs rejected?
- How does Sentinel compute and explain risk?
- Why is an admin approval different from a completed transfer?
- What happens if the program crashes between saving balances and the journal?
- Why are real banking credentials and production use out of scope?
