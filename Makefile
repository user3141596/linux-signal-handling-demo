CC = gcc
CFLAGS = -Wall -Wextra -O2

.PHONY: all clean

all: signal_demo plain_demo data_logger data_logger_unsafe data_logger_plus

signal_demo: src/signal_demo.c
	$(CC) $(CFLAGS) -o signal_demo src/signal_demo.c

plain_demo: src/plain_demo.c
	$(CC) $(CFLAGS) -o plain_demo src/plain_demo.c

data_logger: src/data_logger.c
	$(CC) $(CFLAGS) -o data_logger src/data_logger.c

data_logger_unsafe: src/data_logger_unsafe.c
	$(CC) $(CFLAGS) -o data_logger_unsafe src/data_logger_unsafe.c

data_logger_plus: src/data_logger_plus.c
	$(CC) $(CFLAGS) -o data_logger_plus src/data_logger_plus.c

clean:
	rm -f signal_demo plain_demo data_logger data_logger_unsafe data_logger_plus
	rm -f progress_safe.log progress_unsafe.log progress_plus.log
