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

int main(int argc, const char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s /path/to/wasm [wasm arguments ...]\n", argv[0]);
        return 1;
    }

    // get abs path
    char absPath[PATH_MAX];
    memset(absPath, 0, PATH_MAX);

    if (realpath(argv[1], absPath) == NULL) {
        fprintf(stderr, "Couldn't get realpath of %s: %s\n", argv[1], strerror(errno));
        return 2;
    }

    // allocate buffer
    size_t size = strlen(absPath) + 1;
    for (int i = 1; i < argc; i++) {
        size += strlen(argv[i]) + 1;
    }

    char *buf = (char*) malloc(size);
    if (buf == NULL) {
        fprintf(stderr, "Out of memory\n");
        return 3;
    }

    // copy to buffer
    strcpy(buf, absPath);
    size_t tmpSize = strlen(absPath);
    buf[tmpSize++] = '\r';

    for (int i = 1; i < argc; i++) {
        strcpy(buf+tmpSize, argv[i]);

        tmpSize += strlen(argv[i]);
        buf[tmpSize++] = '\r';
    }

    // write buffer to wasik
    int fd;
    if ((fd = open(WASIK_RUN_ABSPATH, O_SYNC | O_RDWR)) == -1) {
        fprintf(stderr, "Can't open " WASIK_RUN_ABSPATH ": %s\n", strerror(errno));
        return 3;
    }

    write(fd, buf, size);

    // module should send back the exit code of the wasm/wat through `read`
    int ret;
    if (read(fd, &ret, sizeof(ret)) != sizeof(ret)) {
        fprintf(stderr, "Couldn't get exit code: %s\n", strerror(errno));
        return 4;
    }

    if (close(fd)) {
        fprintf(stderr, "Can't close " WASIK_RUN_ABSPATH ": %s\n", strerror(errno));
        return 4;
    }

    free(buf);
    return ret;
}
