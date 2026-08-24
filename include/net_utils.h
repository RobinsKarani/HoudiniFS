#ifndef NET_UTILS_H
#define NET_UTILS_H

#include <stddef.h>
#include <stdint.h>

/* Sends exactly len bytes across socket, handling partial writes */
int send_all(int sock, const void *buf, size_t len);

/* Receives exactly len bytes from socket, handling partial reads */
int recv_all(int sock, void *buf, size_t len);

/* Creates a client TCP connection to ip:port */
int connect_to_server(const char *ip, int port);

/* Creates and binds a listening TCP server socket */
int create_server_socket(int port, int backlog);

#endif /* NET_UTILS_H */
