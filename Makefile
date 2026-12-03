CC = gcc
CFLAGS = -Wall -Wextra -O2

.PHONY: all clean

all: signal_demo plain_demo

signal_demo: src/signal_demo.c
	$(CC) $(CFLAGS) -o signal_demo src/signal_demo.c

plain_demo: src/plain_demo.c
	$(CC) $(CFLAGS) -o plain_demo src/plain_demo.c

clean:
	rm -f signal_demo plain_demo
