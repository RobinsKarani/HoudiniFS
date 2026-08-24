#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define DEFAULT_PORT 9000
#define DEFAULT_SERVER_IP "127.0.0.1"
#define MAX_FILENAME_LEN 256
#define MAX_FILE_SIZE (50 * 1024 * 1024) // 50MB
#define BUFFER_SIZE 8192
#define STORAGE_DIR "files"
#define EXPIRY_DB "expiry.db"

/* Protocol OpCodes */
typedef enum {
    OP_PING       = 0x00,
    OP_UPLOAD     = 0x01,
    OP_DOWNLOAD   = 0x02,
    OP_LIST       = 0x03,
    OP_DELETE     = 0x04,
    OP_UPDATE_TTL = 0x05,
} opcode_t;

/* Status Codes */
typedef enum {
    STATUS_OK        = 0x00,
    STATUS_ERR       = 0x01,
    STATUS_NOT_FOUND = 0x02,
    STATUS_EXPIRED   = 0x03,
} status_t;

/* Flag Bits */
#define FLAG_NONE         0x00
#define FLAG_BURN_ON_READ 0x01

/* Request Header (Fixed Size across wire) */
#pragma pack(push, 1)
typedef struct {
    uint8_t  opcode;               /* OpCode: OP_UPLOAD, OP_DOWNLOAD, etc. */
    uint8_t  flags;                /* e.g. FLAG_BURN_ON_READ */
    uint32_t ttl_secs;             /* Time-to-live in seconds (Network Byte Order) */
    uint16_t filename_len;         /* Length of filename string */
    char     filename[MAX_FILENAME_LEN]; /* Null-terminated sanitized filename */
    uint64_t file_size;            /* Payload size in bytes (Network Byte Order) */
} request_header_t;

/* Response Header (Fixed Size across wire) */
typedef struct {
    uint8_t  status;               /* Status: STATUS_OK, STATUS_ERR, etc. */
    uint32_t message_len;          /* Optional text message or error description length */
    uint64_t payload_size;         /* Response payload size (e.g. file content or list data) */
} response_header_t;

/* File Info Entry used in OP_LIST payload */
typedef struct {
    char     filename[MAX_FILENAME_LEN];
    uint64_t file_size;
    int64_t  remaining_ttl;        /* Remaining seconds relative to current time */
    uint8_t  flags;
} file_info_entry_t;
#pragma pack(pop)

#endif /* PROTOCOL_H */
