#include "client.h"
#include "protocol.h"
#include "net_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int cmd_ping(int argc, char *argv[]) {
    const char *server_ip = DEFAULT_SERVER_IP;
    int port = DEFAULT_PORT;

    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--server") == 0 || strcmp(argv[i], "-s") == 0) {
            if (i + 1 < argc) server_ip = argv[++i];
        } else if (strcmp(argv[i], "--port") == 0 || strcmp(argv[i], "-p") == 0) {
            if (i + 1 < argc) port = atoi(argv[++i]);
        }
    }

    int sock = connect_to_server(server_ip, port);
    if (sock < 0) {
        fprintf(stderr, "error: server unreachable at %s:%d\n", server_ip, port);
        return 1;
    }

    request_header_t req;
    memset(&req, 0, sizeof(req));
    req.opcode = OP_PING;

    send_all(sock, &req, sizeof(req));

    response_header_t resp;
    if (recv_all(sock, &resp, sizeof(resp)) == 0 && resp.status == STATUS_OK) {
        printf("pong (%s:%d)\n", server_ip, port);
        close(sock);
        return 0;
    }

    close(sock);
    fprintf(stderr, "error: invalid response from server\n");
    return 1;
}

void print_help(const char *prog_name) {
    printf("usage: %s <command> [args] [options]\n\n", prog_name);
    printf("commands:\n");
    printf("  upload <file> [--ttl <dur>] [--burn]   Upload a file with TTL\n");
    printf("  download <file> [-o <dest>]            Download an active file\n");
    printf("  list                                   List active files and TTLs\n");
    printf("  expire <file> --in <dur>               Update file expiration TTL\n");
    printf("  burn <file>                            Delete a file immediately\n");
    printf("  local-burn <file> --in <dur>           Schedule local file deletion\n");
    printf("  ping                                   Check server connectivity\n\n");
    printf("options:\n");
    printf("  --ttl, -t <dur>   Time-to-live (e.g. 30s, 5m, 2h, 1d)\n");
    printf("  --in, -i <dur>    Expiration delay (e.g. 10s, 1m, 3h)\n");
    printf("  --burn, -b        Burn-on-read (delete after single download)\n");
    printf("  --server, -s <ip> Server IP (default: 127.0.0.1)\n");
    printf("  --port, -p <port> Server port (default: 9000)\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_help(argv[0]);
        return 1;
    }

    const char *cmd = argv[1];

    if (strcmp(cmd, "help") == 0 || strcmp(cmd, "--help") == 0 || strcmp(cmd, "-h") == 0) {
        print_help(argv[0]);
        return 0;
    } else if (strcmp(cmd, "upload") == 0 || strcmp(cmd, "up") == 0 || strcmp(cmd, "push") == 0) {
        return cmd_upload(argc - 2, argv + 2);
    } else if (strcmp(cmd, "download") == 0 || strcmp(cmd, "down") == 0 || strcmp(cmd, "pull") == 0 || strcmp(cmd, "get") == 0) {
        return cmd_download(argc - 2, argv + 2);
    } else if (strcmp(cmd, "list") == 0 || strcmp(cmd, "ls") == 0 || strcmp(cmd, "status") == 0) {
        return cmd_list(argc - 2, argv + 2);
    } else if (strcmp(cmd, "expire") == 0 || strcmp(cmd, "ttl") == 0 || strcmp(cmd, "reschedule") == 0) {
        return cmd_expire(argc - 2, argv + 2);
    } else if (strcmp(cmd, "burn") == 0 || strcmp(cmd, "rm") == 0 || strcmp(cmd, "delete") == 0) {
        return cmd_burn(argc - 2, argv + 2);
    } else if (strcmp(cmd, "local-burn") == 0 || strcmp(cmd, "local-shred") == 0) {
        return cmd_local_burn(argc - 2, argv + 2);
    } else if (strcmp(cmd, "ping") == 0) {
        return cmd_ping(argc - 2, argv + 2);
    } else {
        if (access(cmd, F_OK) == 0) {
            return cmd_upload(argc - 1, argv + 1);
        }
        fprintf(stderr, "error: unknown command '%s'. Run '%s --help' for usage.\n", cmd, argv[0]);
        return 1;
    }
}
