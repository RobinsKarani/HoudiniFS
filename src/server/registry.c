#include "registry.h"
#include "storage.h"
#include "shredder.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

#define INITIAL_CAPACITY 64

typedef struct {
    char filename[MAX_FILENAME_LEN];
    uint64_t file_size;
    time_t expiry;
    uint8_t flags;
} entry_record_t;

static entry_record_t *registry_table = NULL;
static size_t registry_count = 0;
static size_t registry_capacity = 0;
static pthread_mutex_t registry_mutex = PTHREAD_MUTEX_INITIALIZER;

static int flush_db_to_disk_locked(void) {
    FILE *tmp = fopen("temp.db", "w");
    if (!tmp) return -1;

    for (size_t i = 0; i < registry_count; i++) {
        fprintf(tmp, "%s %lu %ld %u\n",
                registry_table[i].filename,
                (unsigned long)registry_table[i].file_size,
                (long)registry_table[i].expiry,
                (unsigned int)registry_table[i].flags);
    }

    fclose(tmp);
    return rename("temp.db", EXPIRY_DB);
}

static void load_db_from_disk_locked(void) {
    FILE *fp = fopen(EXPIRY_DB, "r");
    if (!fp) return;

    char line[512];
    char filename[MAX_FILENAME_LEN];
    uint64_t size;
    long expiry_val;
    int flags_val;

    while (fgets(line, sizeof(line), fp)) {
        int parsed = sscanf(line, "%255s %lu %ld %d", filename, &size, &expiry_val, &flags_val);
        if (parsed >= 3) {
            if (registry_count >= registry_capacity) {
                size_t new_cap = registry_capacity == 0 ? INITIAL_CAPACITY : registry_capacity * 2;
                entry_record_t *new_table = realloc(registry_table, sizeof(entry_record_t) * new_cap);
                if (!new_table) break;
                registry_table = new_table;
                registry_capacity = new_cap;
            }

            strncpy(registry_table[registry_count].filename, filename, MAX_FILENAME_LEN - 1);
            registry_table[registry_count].filename[MAX_FILENAME_LEN - 1] = '\0';
            registry_table[registry_count].file_size = (parsed >= 4) ? size : 0;
            registry_table[registry_count].expiry = (time_t)expiry_val;
            registry_table[registry_count].flags = (parsed >= 4) ? (uint8_t)flags_val : 0;
            registry_count++;
        }
    }

    fclose(fp);
}

int registry_init(void) {
    pthread_mutex_init(&registry_mutex, NULL);

    pthread_mutex_lock(&registry_mutex);
    registry_table = malloc(sizeof(entry_record_t) * INITIAL_CAPACITY);
    registry_capacity = INITIAL_CAPACITY;
    registry_count = 0;

    load_db_from_disk_locked();
    pthread_mutex_unlock(&registry_mutex);

    return registry_sweep_and_purge();
}

void registry_cleanup(void) {
    pthread_mutex_lock(&registry_mutex);
    if (registry_table) {
        free(registry_table);
        registry_table = NULL;
    }
    registry_count = 0;
    registry_capacity = 0;
    pthread_mutex_unlock(&registry_mutex);
    pthread_mutex_destroy(&registry_mutex);
}

int registry_save_or_update(const char *filename, uint64_t file_size, time_t expiry, uint8_t flags) {
    if (!filename || !*filename) return -1;

    pthread_mutex_lock(&registry_mutex);

    for (size_t i = 0; i < registry_count; i++) {
        if (strcmp(registry_table[i].filename, filename) == 0) {
            registry_table[i].file_size = file_size;
            registry_table[i].expiry = expiry;
            registry_table[i].flags = flags;
            int res = flush_db_to_disk_locked();
            pthread_mutex_unlock(&registry_mutex);
            return res;
        }
    }

    if (registry_count >= registry_capacity) {
        size_t new_cap = registry_capacity * 2;
        entry_record_t *new_table = realloc(registry_table, sizeof(entry_record_t) * new_cap);
        if (!new_table) {
            pthread_mutex_unlock(&registry_mutex);
            return -1;
        }
        registry_table = new_table;
        registry_capacity = new_cap;
    }

    strncpy(registry_table[registry_count].filename, filename, MAX_FILENAME_LEN - 1);
    registry_table[registry_count].filename[MAX_FILENAME_LEN - 1] = '\0';
    registry_table[registry_count].file_size = file_size;
    registry_table[registry_count].expiry = expiry;
    registry_table[registry_count].flags = flags;
    registry_count++;

    int res = flush_db_to_disk_locked();
    pthread_mutex_unlock(&registry_mutex);
    return res;
}

int registry_get(const char *filename, uint64_t *out_size, time_t *out_expiry, uint8_t *out_flags) {
    if (!filename || !*filename) return -1;

    pthread_mutex_lock(&registry_mutex);
    time_t now = time(NULL);

    for (size_t i = 0; i < registry_count; i++) {
        if (strcmp(registry_table[i].filename, filename) == 0) {
            if (registry_table[i].expiry > now) {
                if (out_size) *out_size = registry_table[i].file_size;
                if (out_expiry) *out_expiry = registry_table[i].expiry;
                if (out_flags) *out_flags = registry_table[i].flags;
                pthread_mutex_unlock(&registry_mutex);
                return 0;
            }
            break;
        }
    }

    pthread_mutex_unlock(&registry_mutex);
    return -1;
}

int registry_update_ttl(const char *filename, uint32_t new_ttl_secs) {
    if (!filename || !*filename) return -1;

    pthread_mutex_lock(&registry_mutex);
    time_t now = time(NULL);

    for (size_t i = 0; i < registry_count; i++) {
        if (strcmp(registry_table[i].filename, filename) == 0) {
            if (registry_table[i].expiry > now) {
                registry_table[i].expiry = now + new_ttl_secs;
                flush_db_to_disk_locked();
                pthread_mutex_unlock(&registry_mutex);
                return 0;
            }
            break;
        }
    }

    pthread_mutex_unlock(&registry_mutex);
    return -1;
}

int registry_delete(const char *filename) {
    if (!filename || !*filename) return -1;

    pthread_mutex_lock(&registry_mutex);

    for (size_t i = 0; i < registry_count; i++) {
        if (strcmp(registry_table[i].filename, filename) == 0) {
            registry_table[i] = registry_table[registry_count - 1];
            registry_count--;
            flush_db_to_disk_locked();
            pthread_mutex_unlock(&registry_mutex);
            return 0;
        }
    }

    pthread_mutex_unlock(&registry_mutex);
    return -1;
}

int registry_list_active(file_info_entry_t **out_entries, size_t *out_count) {
    if (!out_entries || !out_count) return -1;

    pthread_mutex_lock(&registry_mutex);
    time_t now = time(NULL);

    size_t count = 0;
    for (size_t i = 0; i < registry_count; i++) {
        if (registry_table[i].expiry > now) {
            count++;
        }
    }

    file_info_entry_t *array = NULL;
    if (count > 0) {
        array = malloc(sizeof(file_info_entry_t) * count);
        if (array) {
            size_t idx = 0;
            for (size_t i = 0; i < registry_count && idx < count; i++) {
                if (registry_table[i].expiry > now) {
                    strncpy(array[idx].filename, registry_table[i].filename, MAX_FILENAME_LEN - 1);
                    array[idx].filename[MAX_FILENAME_LEN - 1] = '\0';
                    array[idx].file_size = registry_table[i].file_size;
                    array[idx].remaining_ttl = (int64_t)(registry_table[i].expiry - now);
                    array[idx].flags = registry_table[i].flags;
                    idx++;
                }
            }
        } else {
            count = 0;
        }
    }

    pthread_mutex_unlock(&registry_mutex);

    *out_entries = array;
    *out_count = count;
    return 0;
}

int registry_sweep_and_purge(void) {
    pthread_mutex_lock(&registry_mutex);
    time_t now = time(NULL);

    size_t write_idx = 0;
    int modified = 0;

    for (size_t i = 0; i < registry_count; i++) {
        if (registry_table[i].expiry <= now) {
            char path[512];
            if (get_file_path(registry_table[i].filename, path, sizeof(path)) == 0) {
                secure_shred_and_unlink(path);
                printf("reaper: purged %s\n", registry_table[i].filename);
                fflush(stdout);
            }
            modified = 1;
        } else {
            if (write_idx != i) {
                registry_table[write_idx] = registry_table[i];
            }
            write_idx++;
        }
    }

    registry_count = write_idx;

    if (modified) {
        flush_db_to_disk_locked();
    }

    pthread_mutex_unlock(&registry_mutex);
    return 0;
}
