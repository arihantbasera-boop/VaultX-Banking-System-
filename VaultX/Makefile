CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic
SOURCES = main.c banking.c accounts.c storage.c transfers.c fraud.c pending.c review_engine.c activity.c admin.c approved_execute.c executor.c coordinator.c journal.c transaction_apply.c demo_reset.c
TARGET = vaultx

all:
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET) vaultx.exe *.o
