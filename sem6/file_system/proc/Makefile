CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

TARGET = proc
SRCS = main.c proc_info.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
