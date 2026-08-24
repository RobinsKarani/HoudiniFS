#include "protocol.h"
#include "net_utils.h"
#include "storage.h"
#include "registry.h"
#include "server.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <arpa/inet.h>

static int server_fd = -1;

static void handle_signal(int sig) {
    (void)sig;
    if (server_fd >= 0) close(server_fd);
    registry_cleanup();
    _exit(0);
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "error: invalid port '%s', using default %d\n", argv[1], DEFAULT_PORT);
            port = DEFAULT_PORT;
        }
    }

    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    if (init_storage_dir(STORAGE_DIR) != 0) {
        perror("error: failed to initialize storage directory");
        return 1;
    }

    if (registry_init() != 0) {
        perror("error: failed to initialize metadata registry");
        return 1;
    }

    pthread_t reaper_tid;
    if (pthread_create(&reaper_tid, NULL, reaper_thread, NULL) != 0) {
        perror("error: failed to start reaper thread");
        return 1;
    }
    pthread_detach(reaper_tid);

    server_fd = create_server_socket(port, 128);
    if (server_fd < 0) {
        fprintf(stderr, "error: failed to bind server socket on port %d\n", port);
        return 1;
    }

    printf("houdinid: listening on 0.0.0.0:%d (storage: ./%s, db: ./%s)\n", port, STORAGE_DIR, EXPIRY_DB);
    fflush(stdout);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_sock = accept(server_fd, (struct sockaddr *)&client_addr, &addr_len);
        if (client_sock < 0) continue;

        pthread_t client_tid;
        if (pthread_create(&client_tid, NULL, client_handler_thread, (void *)(intptr_t)client_sock) == 0) {
            pthread_detach(client_tid);
        } else {
            close(client_sock);
        }
    }

    return 0;
}
