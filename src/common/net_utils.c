#include "net_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>

int send_all(int sock, const void *buf, size_t len) {
    const char *ptr = (const char *)buf;
    size_t total_sent = 0;

    while (total_sent < len) {
        ssize_t bytes = send(sock, ptr + total_sent, len - total_sent, 0);
        if (bytes < 0) {
            if (errno == EINTR) continue;
            perror("send_all error");
            return -1;
        }
        if (bytes == 0) return -1;
        total_sent += (size_t)bytes;
    }
    return 0;
}

int recv_all(int sock, void *buf, size_t len) {
    char *ptr = (char *)buf;
    size_t total_recv = 0;

    while (total_recv < len) {
        ssize_t bytes = recv(sock, ptr + total_recv, len - total_recv, 0);
        if (bytes < 0) {
            if (errno == EINTR) continue;
            perror("recv_all error");
            return -1;
        }
        if (bytes == 0) {
            /* Connection closed prematurely */
            return -1;
        }
        total_recv += (size_t)bytes;
    }
    return 0;
}

int connect_to_server(const char *ip, int port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket creation failed");
        return -1;
    }

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons((uint16_t)port);

    if (inet_pton(AF_INET, ip, &serv_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid address / Address not supported: %s\n", ip);
        close(sock);
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connect failed");
        close(sock);
        return -1;
    }

    return sock;
}

int create_server_socket(int port, int backlog) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        return -1;
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt SO_REUSEADDR failed");
    }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons((uint16_t)port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, backlog) < 0) {
        perror("listen failed");
        close(server_fd);
        return -1;
    }

    return server_fd;
}
