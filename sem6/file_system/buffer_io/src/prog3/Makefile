CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -pthread

TARGETS = buf_main buf_thread unbuf_main unbuf_thread

all: $(TARGETS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGETS) result.txt

.PHONY: all clean
