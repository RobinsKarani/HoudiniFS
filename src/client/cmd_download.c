#include "client.h"
#include "protocol.h"
#include "net_utils.h"
#include "time_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int cmd_download(int argc, char *argv[]) {
    if (argc < 1) {
        fprintf(stderr, "usage: houdini download <filename> [-o <destination>] [--server <ip>] [--port <port>]\n");
        return 1;
    }

    const char *filename = argv[0];
    const char *dest_path = filename;
    const char *server_ip = DEFAULT_SERVER_IP;
    int port = DEFAULT_PORT;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 || strcmp(argv[i], "--out") == 0 || strcmp(argv[i], "--output") == 0) {
            if (i + 1 < argc) dest_path = argv[++i];
        } else if (strcmp(argv[i], "--server") == 0 || strcmp(argv[i], "-s") == 0) {
            if (i + 1 < argc) server_ip = argv[++i];
        } else if (strcmp(argv[i], "--port") == 0 || strcmp(argv[i], "-p") == 0) {
            if (i + 1 < argc) port = atoi(argv[++i]);
        } else if (i == 1 && argv[i][0] != '-') {
            dest_path = argv[i];
        }
    }

    int sock = connect_to_server(server_ip, port);
    if (sock < 0) {
        fprintf(stderr, "error: failed to connect to server at %s:%d\n", server_ip, port);
        return 1;
    }

    request_header_t req;
    memset(&req, 0, sizeof(req));
    req.opcode = OP_DOWNLOAD;
    req.filename_len = (uint16_t)strlen(filename);
    strncpy(req.filename, filename, sizeof(req.filename) - 1);

    if (send_all(sock, &req, sizeof(req)) != 0) {
        fprintf(stderr, "error: failed to send download request\n");
        close(sock);
        return 1;
    }

    response_header_t resp;
    if (recv_all(sock, &resp, sizeof(resp)) != 0) {
        fprintf(stderr, "error: failed to receive response from server\n");
        close(sock);
        return 1;
    }

    char msg[512] = {0};
    if (resp.message_len > 0 && resp.message_len < sizeof(msg)) {
        recv_all(sock, msg, resp.message_len);
    }

    if (resp.status != STATUS_OK) {
        if (resp.status == STATUS_NOT_FOUND) {
            fprintf(stderr, "error: file '%s' not found or expired\n", filename);
        } else {
            fprintf(stderr, "error: %s\n", msg[0] ? msg : "server error");
        }
        close(sock);
        return 1;
    }

    FILE *fp = fopen(dest_path, "wb");
    if (!fp) {
        perror("error: failed to open destination file");
        close(sock);
        return 1;
    }

    char buffer[BUFFER_SIZE];
    uint64_t received = 0;
    int err = 0;

    while (received < resp.payload_size) {
        size_t to_read = (resp.payload_size - received > sizeof(buffer)) ? sizeof(buffer) : (size_t)(resp.payload_size - received);
        if (recv_all(sock, buffer, to_read) != 0 || fwrite(buffer, 1, to_read, fp) != to_read) {
            err = 1;
            break;
        }
        received += to_read;
    }

    fclose(fp);
    close(sock);

    if (err) {
        unlink(dest_path);
        fprintf(stderr, "error: stream interrupted during download\n");
        return 1;
    }

    char size_str[32];
    format_file_size(resp.payload_size, size_str, sizeof(size_str));
    printf("downloaded: %s -> %s (%s)\n", filename, dest_path, size_str);
    return 0;
}
