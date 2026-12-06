/*
 * data_logger.c
 *
 * A more realistic signal-handling demo: a program that continuously
 * "processes" data and writes it to a log file, while supporting:
 *
 *   1. Ctrl+C (SIGINT)        -> safe shutdown: flush + save everything
 *                                 written so far, then exit cleanly.
 *   2. Ctrl+C a SECOND time   -> force an immediate exit, skipping the
 *                                 safe shutdown (any buffered-but-not-yet-
 *                                 flushed records are lost on purpose,
 *                                 to show what "unsafe" looks like).
 *   3. `kill -SIGUSR1 <pid>`  -> print current progress without
 *                                 stopping or exiting.
 *
 * Compare this to data_logger_unsafe.c, which does the exact same
 * work but has NO signal handling at all: a single Ctrl+C there kills
 * the process immediately and loses every record still sitting in the
 * stdio write buffer.
 *
 * Design notes (worth mentioning in the oral report):
 *   - Handlers only set `volatile sig_atomic_t` flags; the main loop
 *     does the actual work. This is the recommended pattern because
 *     most C library functions (including printf/fprintf) are NOT
 *     guaranteed "async-signal-safe" to call from inside a handler.
 *   - The one exception here is the SECOND SIGINT: to make "force quit
 *     right now" truly immediate (not delayed until the next loop
 *     check), its handler calls write() and _exit() directly, which
 *     ARE async-signal-safe.
 */

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define LOG_FILE "progress_safe.log"
#define SHUTDOWN_DELAY_SECONDS 4

static volatile sig_atomic_t shutdown_requested = 0;
static volatile sig_atomic_t progress_requested = 0;
static volatile sig_atomic_t sigint_count = 0;

static void handle_sigint(int sig) {
    (void)sig;
    sigint_count++;

    if (sigint_count == 1) {
        shutdown_requested = 1;
        const char msg[] =
            "\n[Signal] SIGINT caught. Saving progress and shutting down safely... "
            "(press Ctrl+C again to force quit immediately)\n";
        ssize_t written = write(STDOUT_FILENO, msg, sizeof(msg) - 1);
        (void)written;
    } else {
        const char msg[] =
            "\n[Signal] Second SIGINT caught. Forcing immediate exit — "
            "any unsaved data will be lost!\n";
        ssize_t written = write(STDOUT_FILENO, msg, sizeof(msg) - 1);
        (void)written;
        _exit(1);
    }
}

static void handle_sigusr1(int sig) {
    (void)sig;
    progress_requested = 1;
}

int main(void) {
    struct sigaction sa_int = {0};
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sigaction(SIGINT, &sa_int, NULL);

    struct sigaction sa_usr1 = {0};
    sa_usr1.sa_handler = handle_sigusr1;
    sigemptyset(&sa_usr1.sa_mask);
    sigaction(SIGUSR1, &sa_usr1, NULL);

    FILE *fp = fopen(LOG_FILE, "w");
    if (!fp) {
        perror("fopen");
        return 1;
    }
    /* Fully-buffered, large buffer: records sit in memory and are NOT
     * written to disk until we explicitly fflush(), or the buffer fills,
     * or fclose() runs. This makes the "safe shutdown saves everything"
     * behavior clearly visible. */
    setvbuf(fp, NULL, _IOFBF, 8192);

    int counter = 0;
    printf("PID: %d\n", getpid());
    printf("Writing records to %s every second. Press Ctrl+C to stop safely,\n", LOG_FILE);
    printf("press it twice to force quit, or run 'kill -SIGUSR1 %d' from another\n", getpid());
    printf("terminal to check progress without stopping.\n\n");

    while (!shutdown_requested) {
        counter++;

        time_t now = time(NULL);
        char timestr[9];
        strftime(timestr, sizeof(timestr), "%H:%M:%S", localtime(&now));

        fprintf(fp, "Record %d written at %s\n", counter, timestr);
        printf("Working... record %d (buffered, not yet flushed to disk)\n", counter);

        if (progress_requested) {
            printf("[Progress] %d records processed so far (pending flush).\n", counter);
            progress_requested = 0;
        }

        sleep(1);
    }

    /* Graceful shutdown. This deliberately takes a few seconds — real
     * cleanup (flushing a large buffer, closing a network connection,
     * finishing a database transaction) often isn't instant either.
     * While this delay runs, SIGINT is still being handled: pressing
     * Ctrl+C again during this window triggers the second-SIGINT path
     * above, which calls _exit() immediately and skips the fflush()
     * below entirely — so even "the safe version" loses data if you
     * force-quit it before it finishes saving. */
    printf("[Shutdown] Saving final data, please wait... "
           "(press Ctrl+C again to abort immediately)\n");
    for (int i = 0; i < SHUTDOWN_DELAY_SECONDS; i++) {
        sleep(1);
    }

    fflush(fp);
    fclose(fp);
    printf("[Safe Shutdown] Flushed and saved %d records to %s. Goodbye.\n",
           counter, LOG_FILE);

    return 0;
}
