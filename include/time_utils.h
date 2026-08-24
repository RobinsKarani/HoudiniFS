#ifndef TIME_UTILS_H
#define TIME_UTILS_H

#include <stdint.h>
#include <stddef.h>

/* Parses duration strings like "30s", "15m", "2h", "1d" into seconds.
   Returns 0 on success, -1 on invalid format. */
int parse_duration(const char *str, uint32_t *out_seconds);

/* Formats remaining seconds as HH:MM:SS or "Xd Yh Zm" */
void format_countdown(int64_t remaining_secs, char *buf, size_t buf_len);

/* Formats raw byte count into human readable units (B, KB, MB, GB) */
void format_file_size(uint64_t bytes, char *buf, size_t buf_len);

#endif /* TIME_UTILS_H */
