#include "storage.h"
#include "protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int init_storage_dir(const char *dir_path) {
    const char *dir = dir_path ? dir_path : STORAGE_DIR;
    struct stat st;
    if (stat(dir, &st) == -1) {
        return mkdir(dir, 0755);
    }
    return 0;
}

int is_safe_filename(const char *filename) {
    if (!filename || !*filename) return 0;
    size_t len = strlen(filename);
    if (len >= MAX_FILENAME_LEN) return 0;

    /* Check for leading '.' or hidden files, path traversal chars */
    if (filename[0] == '.') return 0;

    for (size_t i = 0; i < len; i++) {
        char c = filename[i];
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
            return 0;
        }
        if ((unsigned char)c < 32) {
            return 0; /* Non-printable control char */
        }
    }

    if (strstr(filename, "..") != NULL) {
        return 0;
    }

    return 1;
}

int get_file_path(const char *filename, char *out_path, size_t out_len) {
    if (!filename || !out_path || out_len == 0) return -1;
    if (!is_safe_filename(filename)) return -1;

    int n = snprintf(out_path, out_len, "%s/%s", STORAGE_DIR, filename);
    if (n < 0 || (size_t)n >= out_len) return -1;

    return 0;
}
