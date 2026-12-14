/*
 * data_logger_plus.c  (extends src/data_logger.c)
 *
 * A data-logging program with a safe-interrupt mechanism.
 * It shows that Linux signals are not only for stopping a program:
 * they can also protect data, control the process, and query progress.
 *
 *   Signal              How to send it           What the program does
 *   ------------------  -----------------------  ---------------------------------
 *   SIGINT              Ctrl+C                   save everything, then exit safely
 *   SIGINT (2nd time)   Ctrl+C again             force quit now (unsaved data lost)
 *   SIGTERM             kill <pid>               same safe shutdown as Ctrl+C   [NEW]
 *   SIGUSR1             kill -USR1 <pid>         print progress, keep running
 *   SIGUSR2             kill -USR2 <pid>         save to disk now, keep running [NEW]
 *   SIGTSTP / SIGCONT   Ctrl+Z, then fg          save first, pause, then resume [NEW]
 *   SIGKILL             kill -9 <pid>            cannot be caught: data is lost
 *
 * Rule used everywhere: a handler only sets a flag (volatile sig_atomic_t).
 * The main loop does the real work, because printf/fprintf/fflush are not
 * async-signal-safe. The only exception is the second Ctrl+C, which uses
 * write() and _exit(), both async-signal-safe.
 *
 * Build:  make data_logger_plus
 */

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define LOG_FILE "progress_plus.log"
#define SHUTDOWN_DELAY_SECONDS 3

static volatile sig_atomic_t shutdown_requested = 0;   /* SIGINT / SIGTERM */
static volatile sig_atomic_t shutdown_signal = 0;      /* which one        */
static volatile sig_atomic_t sigint_count = 0;
static volatile sig_atomic_t progress_requested = 0;   /* SIGUSR1 */
static volatile sig_atomic_t checkpoint_requested = 0; /* SIGUSR2 */
static volatile sig_atomic_t pause_requested = 0;      /* SIGTSTP */
static volatile sig_atomic_t resumed = 0;              /* SIGCONT */

static void handle_shutdown(int sig) {
    if (sig == SIGINT) {
        sigint_count++;
        if (sigint_count >= 2) {
            const char msg[] = "\n[Signal] Second Ctrl+C: force quit, unsaved data is lost!\n";
            ssize_t n = write(STDOUT_FILENO, msg, sizeof(msg) - 1);
            (void)n;
            _exit(1);
        }
    }
    shutdown_signal = sig;
    shutdown_requested = 1;
}

static void handle_flag(int sig) {
    if (sig == SIGUSR1) progress_requested = 1;
    else if (sig == SIGUSR2) checkpoint_requested = 1;
    else if (sig == SIGTSTP) pause_requested = 1;
    else if (sig == SIGCONT) resumed = 1;
}

static void install(int sig, void (*handler)(int)) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(sig, &sa, NULL) == -1)
        perror("sigaction");
}

int main(void) {
    install(SIGINT, handle_shutdown);
    install(SIGTERM, handle_shutdown);
    install(SIGUSR1, handle_flag);
    install(SIGUSR2, handle_flag);
    install(SIGTSTP, handle_flag);
    install(SIGCONT, handle_flag);

    FILE *fp = fopen(LOG_FILE, "w");
    if (!fp) {
        perror("fopen");
        return 1;
    }
    /* Big buffer: records stay in memory until we flush, so saving
     * (or losing) data is easy to see in the log file. */
    setvbuf(fp, NULL, _IOFBF, 8192);

    int written = 0;   /* records handed to fprintf        */
    int saved = 0;     /* records known to be on disk      */
    time_t start = time(NULL);
    pid_t pid = getpid();

    printf("PID: %d   log file: %s\n", pid, LOG_FILE);
    printf("  Ctrl+C / kill %d          -> save and exit safely\n", pid);
    printf("  kill -USR1 %d             -> show progress\n", pid);
    printf("  kill -USR2 %d             -> save now, keep running\n", pid);
    printf("  Ctrl+Z, then fg            -> save, pause, resume\n");
    printf("  kill -9 %d                -> cannot be caught (data lost)\n\n", pid);

    while (!shutdown_requested) {
        written++;
        char timestr[9];
        time_t now = time(NULL);
        strftime(timestr, sizeof(timestr), "%H:%M:%S", localtime(&now));
        fprintf(fp, "Record %d written at %s\n", written, timestr);
        printf("Working... record %d\n", written);

        if (progress_requested) {
            progress_requested = 0;
            printf("[Progress] %d records written, %d saved to disk, %d waiting in memory, "
                   "running %ld s\n",
                   written, saved, written - saved, (long)(time(NULL) - start));
        }

        if (checkpoint_requested) {
            checkpoint_requested = 0;
            fflush(fp);
            saved = written;
            printf("[Checkpoint] Saved %d records to disk. Still running.\n", saved);
        }

        if (pause_requested) {
            pause_requested = 0;
            fflush(fp);
            saved = written;
            printf("[Pause] Saved %d records, pausing now. Type 'fg' (or kill -CONT %d) to resume.\n",
                   saved, pid);
            fflush(stdout);
            raise(SIGSTOP);          /* really stop; SIGSTOP cannot be caught */
        }

        if (resumed) {
            resumed = 0;
            printf("[Resume] Got SIGCONT, continuing from record %d.\n", written + 1);
        }

        sleep(1);   /* a signal wakes this up early, so replies come quickly */
    }

    printf("[Shutdown] Got %s. Saving final data, please wait... "
           "(Ctrl+C again aborts)\n",
           shutdown_signal == SIGTERM ? "SIGTERM (kill)" : "SIGINT (Ctrl+C)");
    for (int i = 0; i < SHUTDOWN_DELAY_SECONDS; i++)
        sleep(1);

    fflush(fp);
    fclose(fp);
    printf("[Safe Shutdown] Saved all %d records to %s. Goodbye.\n", written, LOG_FILE);
    return 0;
}
