/*
 * data_logger_unsafe.c
 *
 * The "before" picture: does the exact same work as data_logger.c
 * (writes a numbered record to a log file once a second), but
 * registers NO signal handler at all.
 *
 * Pressing Ctrl+C here uses Linux's default SIGINT action: the
 * process is terminated immediately, with no chance to flush
 * whatever is still sitting in the stdio write buffer. Because the
 * file stream below is fully-buffered with an 8KB buffer, and each
 * record is only ~30 bytes, you can let this run for a while,
 * press Ctrl+C, and then find that progress_unsafe.log is EMPTY (or
 * missing however many records hadn't yet filled the buffer) —
 * even though the terminal clearly printed "Working... record N"
 * for every single one of them.
 *
 * Run this, then run data_logger.c, and compare progress_unsafe.log
 * against progress_safe.log afterwards.
 */

#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define LOG_FILE "progress_unsafe.log"

int main(void) {
    FILE *fp = fopen(LOG_FILE, "w");
    if (!fp) {
        perror("fopen");
        return 1;
    }
    setvbuf(fp, NULL, _IOFBF, 8192);

    int counter = 0;
    printf("PID: %d\n", getpid());
    printf("Writing records to %s every second. Press Ctrl+C to stop.\n", LOG_FILE);
    printf("(This version has NO signal handler — watch what happens to the file.)\n\n");

    while (1) {
        counter++;

        time_t now = time(NULL);
        char timestr[9];
        strftime(timestr, sizeof(timestr), "%H:%M:%S", localtime(&now));

        fprintf(fp, "Record %d written at %s\n", counter, timestr);
        printf("Working... record %d (buffered, not yet flushed to disk)\n", counter);

        sleep(1);
    }

    return 0;
}
