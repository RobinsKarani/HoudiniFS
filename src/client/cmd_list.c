#include "client.h"
#include "protocol.h"
#include "net_utils.h"
#include "time_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int cmd_list(int argc, char *argv[]) {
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
        fprintf(stderr, "error: failed to connect to server at %s:%d\n", server_ip, port);
        return 1;
    }

    request_header_t req;
    memset(&req, 0, sizeof(req));
    req.opcode = OP_LIST;

    if (send_all(sock, &req, sizeof(req)) != 0) {
        fprintf(stderr, "error: failed to send list request\n");
        close(sock);
        return 1;
    }

    response_header_t resp;
    if (recv_all(sock, &resp, sizeof(resp)) != 0) {
        fprintf(stderr, "error: failed to receive list header\n");
        close(sock);
        return 1;
    }

    if (resp.status != STATUS_OK) {
        char err_msg[512] = {0};
        if (resp.message_len > 0 && resp.message_len < sizeof(err_msg)) {
            recv_all(sock, err_msg, resp.message_len);
        }
        fprintf(stderr, "error: list failed: %s\n", err_msg[0] ? err_msg : "server error");
        close(sock);
        return 1;
    }

    if (resp.message_len > 0) {
        char discard[512];
        size_t to_discard = resp.message_len;
        while (to_discard > 0) {
            size_t chunk = to_discard > sizeof(discard) ? sizeof(discard) : to_discard;
            recv_all(sock, discard, chunk);
            to_discard -= chunk;
        }
    }

    size_t count = (size_t)(resp.payload_size / sizeof(file_info_entry_t));
    if (count == 0) {
        printf("no active files on %s:%d\n", server_ip, port);
        close(sock);
        return 0;
    }

    file_info_entry_t *entries = malloc(resp.payload_size);
    if (!entries) {
        close(sock);
        return 1;
    }

    if (recv_all(sock, entries, resp.payload_size) != 0) {
        fprintf(stderr, "error: failed to receive list payload\n");
        free(entries);
        close(sock);
        return 1;
    }

    close(sock);

    printf("%-28s %-10s %-16s %-14s %-10s\n", "FILENAME", "SIZE", "TTL REMAINING", "MODE", "STATUS");
    printf("%-28s %-10s %-16s %-14s %-10s\n", "----------------------------", "----------", "----------------", "--------------", "----------");

    for (size_t i = 0; i < count; i++) {
        char size_buf[32];
        format_file_size(entries[i].file_size, size_buf, sizeof(size_buf));

        char countdown_buf[64];
        format_countdown(entries[i].remaining_ttl, countdown_buf, sizeof(countdown_buf));

        const char *mode_str = (entries[i].flags & FLAG_BURN_ON_READ) ? "burn-on-read" : "standard";
        const char *status_str = entries[i].remaining_ttl <= 0 ? "expired" : "active";

        char disp_name[32];
        if (strlen(entries[i].filename) > 28) {
            strncpy(disp_name, entries[i].filename, 25);
            disp_name[25] = '.';
            disp_name[26] = '.';
            disp_name[27] = '.';
            disp_name[28] = '\0';
        } else {
            strncpy(disp_name, entries[i].filename, sizeof(disp_name) - 1);
            disp_name[sizeof(disp_name) - 1] = '\0';
        }

        printf("%-28s %-10s %-16s %-14s %-10s\n",
               disp_name, size_buf, countdown_buf, mode_str, status_str);
    }

    free(entries);
    return 0;
}
