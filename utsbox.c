#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    if (unshare(CLONE_NEWUTS) == -1) {
        perror("unshare");
        return EXIT_FAILURE;
    }

    const char *name = "mini-box";
    if (sethostname(name, strlen(name)) == -1) {
        perror("sethostname");
        return EXIT_FAILURE;
    }

    execlp("hostname", "hostname", (char *)NULL);
    perror("execlp");
    return EXIT_FAILURE;
}
