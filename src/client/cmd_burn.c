#include "client.h"
#include "protocol.h"
#include "net_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int cmd_burn(int argc, char *argv[]) {
    if (argc < 1) {
        fprintf(stderr, "usage: houdini burn <filename> [--server <ip>] [--port <port>]\n");
        return 1;
    }

    const char *filename = argv[0];
    const char *server_ip = DEFAULT_SERVER_IP;
    int port = DEFAULT_PORT;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--server") == 0 || strcmp(argv[i], "-s") == 0) {
            if (i + 1 < argc) server_ip = argv[++i];
        } else if (strcmp(argv[i], "--port") == 0 || strcmp(argv[i], "-p") == 0) {
            if (i + 1 < argc) port = atoi(argv[++i]);
        }
    }

    int sock = connect_to_server(server_ip, port);
    if (sock < 0) {
        fprintf(stderr, "error: failed to connect to server at %s:%d\n", server_ip, port);
        return 1;
    }

    request_header_t req;
    memset(&req, 0, sizeof(req));
    req.opcode = OP_DELETE;
    req.filename_len = (uint16_t)strlen(filename);
    strncpy(req.filename, filename, sizeof(req.filename) - 1);

    if (send_all(sock, &req, sizeof(req)) != 0) {
        fprintf(stderr, "error: failed to send burn request\n");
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

    close(sock);

    if (resp.status == STATUS_OK) {
        printf("burned: %s (shredded and deleted)\n", filename);
        return 0;
    } else {
        fprintf(stderr, "error: burn failed: %s\n", msg[0] ? msg : "file not found or expired");
        return 1;
    }
}
