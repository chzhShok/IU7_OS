CC := gcc
CFLAGS := -pthread

.PHONY: all clean

all: server client

server: ../pthread/server.c
	$(CC) $(CFLAGS) -o server ../pthread/server.c

client: ../pthread/client.c
	$(CC) $(CFLAGS) -o client ../pthread/client.c

clean:
	rm -f server client *.txt
