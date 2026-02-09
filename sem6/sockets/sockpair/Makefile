CC = gcc
CFLAGS = -Wall -Wextra -std=c99
TARGET = sockpair_compile

all: $(TARGET)

$(TARGET): sockpair_compile.c
	$(CC) $(CFLAGS) sockpair_compile.c

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
