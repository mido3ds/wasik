#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "../../wasik-api.h"

#define WASIK_WRITE_PATH "/proc/"WASIK_RUN_FILE

char buf[BUFFER_SIZE];

// TODO: send version
// TODO: parse and send flags to wasik
// TODO: read and send wasm arguments to wasik

int main(int argc, const char **argv) {
    int fd, ret;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s /path/to/wasm\n", argv[0]);
        return 1;
    }

    if (realpath(argv[1], buf) == NULL) {
        fprintf(stderr, "Couldn't get realpath of %s: %s\n", argv[1], strerror(errno));
        return 2;
    }

    if ((fd = open(WASIK_WRITE_PATH, O_SYNC | O_WRONLY)) == -1) {
        fprintf(stderr, "Can't open " WASIK_WRITE_PATH ": %s\n", strerror(errno));
        return 3;
    }

    ret = write(fd, buf, strlen(buf));

    if (close(fd)) {
        fprintf(stderr, "Can't close " WASIK_WRITE_PATH ": %s\n", strerror(errno));
        return 4;
    }

    return ret;
}