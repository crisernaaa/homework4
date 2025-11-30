// ipc_sockets.c
#include "ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#define SOCKET_PATH "/tmp/chat.sock"

int ipc_server_fd = -1;

int ipc_init_server() {
    struct sockaddr_un addr;
    unlink(SOCKET_PATH);

    if ((ipc_server_fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0) {
        perror("socket");
        return -1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_PATH);

    if (bind(ipc_server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        return -1;
    }

    if (listen(ipc_server_fd, 10) < 0) {
        perror("listen");
        return -1;
    }

    printf("[IPC] UNIX domain socket ready at %s\n", SOCKET_PATH);
    return ipc_server_fd;
}

int ipc_accept_client() {
    int client_fd = accept(ipc_server_fd, NULL, NULL);
    if (client_fd < 0) perror("accept");
    return client_fd;
}

int ipc_init_client() {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_PATH);

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("connect");
        return -1;
    }

    return fd;
}

int ipc_send(int fd, const char *msg) {
    return send(fd, msg, strlen(msg), 0);
}

int ipc_receive(int fd, char *buf, int size) {
    int n = recv(fd, buf, size - 1, 0);
    if (n > 0) buf[n] = 0;
    return n;
}

void ipc_close(int fd) {
    close(fd);
}

