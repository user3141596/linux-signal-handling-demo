/*
 * signal_demo.c
 *
 * Demonstrates custom signal handling on Linux.
 *
 * By default, the kernel terminates a process immediately when it
 * receives SIGINT (Ctrl+C) or SIGTERM (`kill <pid>`), with no chance
 * for the program to clean up. Registering a handler with signal()
 * changes that: the kernel calls our function instead of its default
 * action, so the program decides how and when it actually exits.
 *
 * Try it:
 *   $ ./signal_demo
 *   PID: 4821
 *   Running...
 *   ^C
 *   Caught SIGINT (Ctrl+C)
 *   Running safe shutdown...
 *
 * From a second terminal:
 *   $ kill -SIGTERM 4821      -> caught and handled, same as above
 *   $ kill -SIGKILL 4821      -> terminated instantly, cannot be caught
 */

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void handle_signal(int sig) {
    if (sig == SIGINT)
        printf("\nCaught SIGINT (Ctrl+C)\n");
    else if (sig == SIGTERM)
        printf("\nCaught SIGTERM (kill)\n");

    printf("Running safe shutdown...\n");
    exit(0);
}

int main(void) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    printf("PID: %d\n", getpid());
    printf("Running. Press Ctrl+C, or from another terminal run "
           "'kill -SIGINT %d' or 'kill -SIGTERM %d'...\n",
           getpid(), getpid());

    while (1) {
        printf("Running...\n");
        sleep(1);
    }

    return 0;
}
