CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -pthread

TARGETS = main thread1 thread2

all: $(TARGETS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGETS)

.PHONY: all clean
