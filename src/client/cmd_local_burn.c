#include "client.h"
#include "shredder.h"
#include "time_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>

int cmd_local_burn(int argc, char *argv[]) {
    if (argc < 1) {
        fprintf(stderr, "usage: houdini local-burn <filepath> --in <duration>\n");
        return 1;
    }

    const char *filepath = argv[0];
    uint32_t delay_secs = 60;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--in") == 0 || strcmp(argv[i], "-i") == 0) {
            if (i + 1 < argc) {
                if (parse_duration(argv[++i], &delay_secs) != 0) {
                    fprintf(stderr, "error: invalid duration '%s'\n", argv[i]);
                    return 1;
                }
            }
        } else if (i == 1 && argv[i][0] != '-') {
            if (parse_duration(argv[i], &delay_secs) != 0) {
                delay_secs = atoi(argv[i]);
            }
        }
    }

    char *resolved = realpath(filepath, NULL);
    if (!resolved) {
        perror("error: failed to resolve path");
        return 1;
    }

    char real_path[4096];
    strncpy(real_path, resolved, sizeof(real_path) - 1);
    real_path[sizeof(real_path) - 1] = '\0';
    free(resolved);

    struct stat st;
    if (stat(real_path, &st) != 0) {
        perror("error: file does not exist");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("error: failed to fork background worker");
        return 1;
    }

    if (pid > 0) {
        printf("scheduled local deletion: %s (in %us, pid=%d)\n", real_path, delay_secs, pid);
        return 0;
    }

    setsid();

    int devnull = open("/dev/null", O_RDWR);
    if (devnull >= 0) {
        dup2(devnull, STDIN_FILENO);
        dup2(devnull, STDOUT_FILENO);
        dup2(devnull, STDERR_FILENO);
        close(devnull);
    }

    sleep(delay_secs);
    secure_shred_and_unlink(real_path);
    _exit(0);
}
