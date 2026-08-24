#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>

/* Initializes storage directory on startup */
int init_storage_dir(const char *dir_path);

/* Checks if filename is secure (no path traversal, valid characters) */
int is_safe_filename(const char *filename);

/* Resolves full storage path for a given filename */
int get_file_path(const char *filename, char *out_path, size_t out_len);

#endif /* STORAGE_H */
