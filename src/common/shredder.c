#include "shredder.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

int secure_shred_and_unlink(const char *filepath) {
    if (!filepath || !*filepath) return -1;

    struct stat st;
    if (stat(filepath, &st) != 0) {
        /* File might already be deleted or not found */
        return -1;
    }

    FILE *fp = fopen(filepath, "r+b");
    if (fp) {
        off_t size = st.st_size;
        char zero_buf[4096];
        memset(zero_buf, 0, sizeof(zero_buf));

        off_t written = 0;
        while (written < size) {
            size_t chunk = (size - written > (off_t)sizeof(zero_buf)) ? sizeof(zero_buf) : (size_t)(size - written);
            if (fwrite(zero_buf, 1, chunk, fp) != chunk) {
                break;
            }
            written += chunk;
        }

        fflush(fp);
        fsync(fileno(fp));
        fclose(fp);
    }

    if (truncate(filepath, 0) != 0) {
        /* Non-critical error, continue to unlink */
    }

    return unlink(filepath);
}
