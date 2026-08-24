#include "time_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int parse_duration(const char *str, uint32_t *out_seconds) {
    if (!str || !*str || !out_seconds) return -1;

    char *endptr;
    long val = strtol(str, &endptr, 10);
    if (val <= 0) return -1;

    /* Skip whitespace */
    while (*endptr && isspace((unsigned char)*endptr)) endptr++;

    if (*endptr == '\0' || strcmp(endptr, "s") == 0 || strcmp(endptr, "sec") == 0 || strcmp(endptr, "secs") == 0) {
        *out_seconds = (uint32_t)val;
        return 0;
    } else if (strcmp(endptr, "m") == 0 || strcmp(endptr, "min") == 0 || strcmp(endptr, "mins") == 0) {
        *out_seconds = (uint32_t)(val * 60);
        return 0;
    } else if (strcmp(endptr, "h") == 0 || strcmp(endptr, "hr") == 0 || strcmp(endptr, "hrs") == 0) {
        *out_seconds = (uint32_t)(val * 3600);
        return 0;
    } else if (strcmp(endptr, "d") == 0 || strcmp(endptr, "day") == 0 || strcmp(endptr, "days") == 0) {
        *out_seconds = (uint32_t)(val * 86400);
        return 0;
    }

    return -1;
}

void format_countdown(int64_t remaining_secs, char *buf, size_t buf_len) {
    if (!buf || buf_len == 0) return;

    if (remaining_secs <= 0) {
        snprintf(buf, buf_len, "00:00:00 (Expired)");
        return;
    }

    int64_t days = remaining_secs / 86400;
    int64_t hours = (remaining_secs % 86400) / 3600;
    int64_t mins = (remaining_secs % 3600) / 60;
    int64_t secs = remaining_secs % 60;

    if (days > 0) {
        snprintf(buf, buf_len, "%ldd %02ldh %02ldm", days, hours, mins);
    } else {
        snprintf(buf, buf_len, "%02ld:%02ld:%02ld", hours, mins, secs);
    }
}

void format_file_size(uint64_t bytes, char *buf, size_t buf_len) {
    if (!buf || buf_len == 0) return;

    const char *units[] = {"B", "KB", "MB", "GB"};
    int unit_idx = 0;
    double size = (double)bytes;

    while (size >= 1024.0 && unit_idx < 3) {
        size /= 1024.0;
        unit_idx++;
    }

    if (unit_idx == 0) {
        snprintf(buf, buf_len, "%lu B", (unsigned long)bytes);
    } else {
        snprintf(buf, buf_len, "%.1f %s", size, units[unit_idx]);
    }
}
