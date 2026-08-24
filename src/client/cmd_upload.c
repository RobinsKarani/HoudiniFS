#include "client.h"
#include "protocol.h"
#include "net_utils.h"
#include "time_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <libgen.h>

int cmd_upload(int argc, char *argv[]) {
    if (argc < 1) {
        fprintf(stderr, "usage: houdini upload <filepath> [--ttl <duration>] [--burn] [--server <ip>] [--port <port>]\n");
        return 1;
    }

    const char *filepath = argv[0];
    const char *server_ip = DEFAULT_SERVER_IP;
    int port = DEFAULT_PORT;
    uint32_t ttl_secs = 300;
    uint8_t flags = FLAG_NONE;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--ttl") == 0 || strcmp(argv[i], "-t") == 0) {
            if (i + 1 < argc) {
                if (parse_duration(argv[++i], &ttl_secs) != 0) {
                    fprintf(stderr, "error: invalid TTL '%s'\n", argv[i]);
                    return 1;
                }
            }
        } else if (strcmp(argv[i], "--burn") == 0 || strcmp(argv[i], "-b") == 0) {
            flags |= FLAG_BURN_ON_READ;
        } else if (strcmp(argv[i], "--server") == 0 || strcmp(argv[i], "-s") == 0) {
            if (i + 1 < argc) server_ip = argv[++i];
        } else if (strcmp(argv[i], "--port") == 0 || strcmp(argv[i], "-p") == 0) {
            if (i + 1 < argc) port = atoi(argv[++i]);
        } else if (i == 1 && argv[i][0] != '-') {
            server_ip = argv[i];
        } else if (i == 2 && argv[i][0] != '-') {
            if (parse_duration(argv[i], &ttl_secs) != 0) {
                ttl_secs = atoi(argv[i]);
            }
        }
    }

    struct stat st;
    if (stat(filepath, &st) != 0) {
        perror("error: failed to open local file");
        return 1;
    }

    if (st.st_size > MAX_FILE_SIZE) {
        fprintf(stderr, "error: file size (%lu bytes) exceeds maximum limit\n", (unsigned long)st.st_size);
        return 1;
    }

    FILE *fp = fopen(filepath, "rb");
    if (!fp) {
        perror("error: failed to open file");
        return 1;
    }

    int sock = connect_to_server(server_ip, port);
    if (sock < 0) {
        fprintf(stderr, "error: failed to connect to server at %s:%d\n", server_ip, port);
        fclose(fp);
        return 1;
    }

    char temp_path[512];
    strncpy(temp_path, filepath, sizeof(temp_path) - 1);
    temp_path[sizeof(temp_path) - 1] = '\0';
    char *base_name = basename(temp_path);

    request_header_t req;
    memset(&req, 0, sizeof(req));
    req.opcode = OP_UPLOAD;
    req.flags = flags;
    req.ttl_secs = ttl_secs;
    req.filename_len = (uint16_t)strlen(base_name);
    strncpy(req.filename, base_name, sizeof(req.filename) - 1);
    req.file_size = (uint64_t)st.st_size;

    if (send_all(sock, &req, sizeof(req)) != 0) {
        fprintf(stderr, "error: failed to send request header\n");
        fclose(fp);
        close(sock);
        return 1;
    }

    char buffer[BUFFER_SIZE];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        if (send_all(sock, buffer, bytes_read) != 0) {
            fprintf(stderr, "error: stream transfer failed\n");
            fclose(fp);
            close(sock);
            return 1;
        }
    }
    fclose(fp);

    response_header_t resp;
    if (recv_all(sock, &resp, sizeof(resp)) != 0) {
        fprintf(stderr, "error: failed to receive server response\n");
        close(sock);
        return 1;
    }

    char msg[512] = {0};
    if (resp.message_len > 0 && resp.message_len < sizeof(msg)) {
        recv_all(sock, msg, resp.message_len);
    }

    close(sock);

    if (resp.status == STATUS_OK) {
        printf("uploaded: %s (%lu bytes, ttl=%us%s)\n",
               base_name, (unsigned long)st.st_size, ttl_secs,
               (flags & FLAG_BURN_ON_READ) ? ", burn-on-read" : "");
        return 0;
    } else {
        fprintf(stderr, "error: upload failed: %s\n", msg[0] ? msg : "unknown error");
        return 1;
    }
}
