/*
 * plain_demo.c
 *
 * Baseline program with NO custom signal handling.
 * Pressing Ctrl+C (SIGINT) here uses Linux's default action:
 * the process is terminated immediately, with no cleanup and
 * no message printed. Compare this with signal_demo.c.
 */

#include <stdio.h>
#include <unistd.h>

int main(void) {
    printf("Running. Try Ctrl+C...\n");
    while (1) {
        printf("Running...\n");
        sleep(1);
    }
    return 0;
}
