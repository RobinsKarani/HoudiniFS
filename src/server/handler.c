#include "server.h"
#include "protocol.h"
#include "net_utils.h"
#include "storage.h"
#include "registry.h"
#include "shredder.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <arpa/inet.h>

static void send_response(int sock, uint8_t status, const char *msg, uint64_t payload_size) {
    response_header_t resp;
    memset(&resp, 0, sizeof(resp));
    resp.status = status;
    resp.message_len = msg ? (uint32_t)strlen(msg) : 0;
    resp.payload_size = payload_size;

    send_all(sock, &resp, sizeof(resp));
    if (resp.message_len > 0) {
        send_all(sock, msg, resp.message_len);
    }
}

static void handle_upload(int sock, const request_header_t *req) {
    char filepath[512];
    if (get_file_path(req->filename, filepath, sizeof(filepath)) != 0) {
        send_response(sock, STATUS_ERR, "invalid filename", 0);
        return;
    }

    if (req->file_size > MAX_FILE_SIZE) {
        send_response(sock, STATUS_ERR, "file size exceeds maximum limit", 0);
        return;
    }

    FILE *fp = fopen(filepath, "wb");
    if (!fp) {
        send_response(sock, STATUS_ERR, "failed to open storage file", 0);
        return;
    }

    char buffer[BUFFER_SIZE];
    uint64_t received = 0;
    int err = 0;

    while (received < req->file_size) {
        size_t to_read = (req->file_size - received > sizeof(buffer)) ? sizeof(buffer) : (size_t)(req->file_size - received);
        if (recv_all(sock, buffer, to_read) != 0 || fwrite(buffer, 1, to_read, fp) != to_read) {
            err = 1;
            break;
        }
        received += to_read;
    }

    fclose(fp);

    if (err) {
        unlink(filepath);
        send_response(sock, STATUS_ERR, "upload interrupted", 0);
        return;
    }

    time_t expiry = time(NULL) + req->ttl_secs;
    registry_save_or_update(req->filename, req->file_size, expiry, req->flags);

    printf("upload: %s (%lu bytes, ttl=%us, flags=0x%02x)\n",
           req->filename, (unsigned long)req->file_size, req->ttl_secs, req->flags);
    fflush(stdout);

    send_response(sock, STATUS_OK, "upload complete", 0);
}

static void handle_download(int sock, const request_header_t *req) {
    char filepath[512];
    if (get_file_path(req->filename, filepath, sizeof(filepath)) != 0) {
        send_response(sock, STATUS_ERR, "invalid filename", 0);
        return;
    }

    uint64_t file_size = 0;
    time_t expiry = 0;
    uint8_t flags = 0;

    if (registry_get(req->filename, &file_size, &expiry, &flags) != 0) {
        send_response(sock, STATUS_NOT_FOUND, "file not found or expired", 0);
        return;
    }

    FILE *fp = fopen(filepath, "rb");
    if (!fp) {
        send_response(sock, STATUS_NOT_FOUND, "file missing from disk", 0);
        return;
    }

    send_response(sock, STATUS_OK, "transfer ready", file_size);

    char buffer[BUFFER_SIZE];
    uint64_t sent = 0;
    int err = 0;

    while (sent < file_size) {
        size_t to_read = (file_size - sent > sizeof(buffer)) ? sizeof(buffer) : (size_t)(file_size - sent);
        size_t read_bytes = fread(buffer, 1, to_read, fp);
        if (read_bytes != to_read || send_all(sock, buffer, to_read) != 0) {
            err = 1;
            break;
        }
        sent += to_read;
    }

    fclose(fp);

    if (!err) {
        printf("download: %s (%lu bytes)\n", req->filename, (unsigned long)file_size);
        if (flags & FLAG_BURN_ON_READ) {
            secure_shred_and_unlink(filepath);
            registry_delete(req->filename);
            printf("burn-on-read: %s shredded\n", req->filename);
        }
    }
}

static void handle_list(int sock) {
    file_info_entry_t *entries = NULL;
    size_t count = 0;

    registry_list_active(&entries, &count);
    uint64_t payload_size = (uint64_t)(count * sizeof(file_info_entry_t));

    send_response(sock, STATUS_OK, "ok", payload_size);

    if (count > 0 && entries) {
        send_all(sock, entries, payload_size);
        free(entries);
    }
}

static void handle_delete(int sock, const request_header_t *req) {
    char filepath[512];
    if (get_file_path(req->filename, filepath, sizeof(filepath)) != 0) {
        send_response(sock, STATUS_ERR, "invalid filename", 0);
        return;
    }

    secure_shred_and_unlink(filepath);
    int res = registry_delete(req->filename);

    if (res == 0) {
        printf("burn: %s deleted\n", req->filename);
        send_response(sock, STATUS_OK, "file burned", 0);
    } else {
        send_response(sock, STATUS_NOT_FOUND, "file not found", 0);
    }
}

static void handle_update_ttl(int sock, const request_header_t *req) {
    int res = registry_update_ttl(req->filename, req->ttl_secs);
    if (res == 0) {
        printf("expire: %s ttl set to %us\n", req->filename, req->ttl_secs);
        send_response(sock, STATUS_OK, "ttl updated", 0);
    } else {
        send_response(sock, STATUS_NOT_FOUND, "file not found", 0);
    }
}

void *client_handler_thread(void *arg) {
    int client_sock = (int)(intptr_t)arg;

    request_header_t req;
    if (recv_all(client_sock, &req, sizeof(req)) != 0) {
        close(client_sock);
        return NULL;
    }

    req.filename[sizeof(req.filename) - 1] = '\0';

    switch (req.opcode) {
        case OP_PING:
            send_response(client_sock, STATUS_OK, "pong", 0);
            break;
        case OP_UPLOAD:
            handle_upload(client_sock, &req);
            break;
        case OP_DOWNLOAD:
            handle_download(client_sock, &req);
            break;
        case OP_LIST:
            handle_list(client_sock);
            break;
        case OP_DELETE:
            handle_delete(client_sock, &req);
            break;
        case OP_UPDATE_TTL:
            handle_update_ttl(client_sock, &req);
            break;
        default:
            send_response(client_sock, STATUS_ERR, "unknown opcode", 0);
            break;
    }

    close(client_sock);
    return NULL;
}
