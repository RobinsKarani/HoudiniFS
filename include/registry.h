#ifndef REGISTRY_H
#define REGISTRY_H

#include "protocol.h"
#include <time.h>
#include <stdint.h>
#include <stddef.h>

/* Initializes the registry mutex and performs startup recovery / stale purge */
int registry_init(void);

/* Cleans up registry resources and mutex */
void registry_cleanup(void);

/* Saves or updates a file record (thread-safe) */
int registry_save_or_update(const char *filename, uint64_t file_size, time_t expiry, uint8_t flags);

/* Queries file metadata (thread-safe). Returns 0 on success, -1 if not found or expired */
int registry_get(const char *filename, uint64_t *out_size, time_t *out_expiry, uint8_t *out_flags);

/* Updates TTL of an active file (thread-safe). Returns 0 on success, -1 if not found */
int registry_update_ttl(const char *filename, uint32_t new_ttl_secs);

/* Removes a file from registry (thread-safe) */
int registry_delete(const char *filename);

/* Retrieves a snapshot of all active file entries (thread-safe).
   Caller must free() the *out_entries pointer. */
int registry_list_active(file_info_entry_t **out_entries, size_t *out_count);

/* Scans DB, deletes expired files via shredder, and updates DB (thread-safe) */
int registry_sweep_and_purge(void);

#endif /* REGISTRY_H */
