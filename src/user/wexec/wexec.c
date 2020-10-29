#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#include "../../wasik-api.h"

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

    strncat(buf, argv[1], BUFFER_SIZE-1);

    if ((fd = open(WASIK_RUN_PATH, O_SYNC | O_WRONLY)) == -1) {
        fprintf(stderr, "Can't open " WASIK_RUN_PATH ": %s\n", strerror(errno));
        return 2;
    }

    ret = write(fd, buf, strlen(buf));

    if (close(fd)) {
        fprintf(stderr, "Can't close " WASIK_RUN_PATH ": %s\n", strerror(errno));
        return 3;
    }

    return ret;
}