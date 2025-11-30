// ipc_mq.c
#include "ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mqueue.h>
#include <unistd.h>
#include <fcntl.h>

#define MQ_NAME "/chat_queue"

mqd_t mq;

typedef struct {
    long type;          // 1=broadcast, 2=private
    int from;
    int to;
    char username[32];
    char text[256];
} mq_message_t;

int ipc_init_server() {
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = sizeof(mq_message_t);
    attr.mq_curmsgs = 0;

    mq_unlink(MQ_NAME);

    mq = mq_open(MQ_NAME, O_CREAT | O_RDWR, 0644, &attr);
    if (mq < 0) {
        perror("mq_open");
        return -1;
    }

    printf("[IPC] Message queue ready: %s\n", MQ_NAME);
    return mq;
}

// Server receives messages sent by clients
int ipc_receive(int unused, char *buf, int size) {
    mq_message_t msg;
    ssize_t n = mq_receive(mq, (char*)&msg, sizeof(msg), NULL);
    if (n <= 0) return -1;

    snprintf(buf, size, "%s: %s\n", msg.username, msg.text);
    return strlen(buf);
}

// Clients send messages to server
int ipc_send(int unused, const char *text) {
    mq_message_t msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = 1;
    strcpy(msg.text, text);
    strcpy(msg.username, "client");

    return mq_send(mq, (char*)&msg, sizeof(msg), 0);
}

int ipc_init_client() {
    mq = mq_open(MQ_NAME, O_RDWR);
    if (mq < 0) {
        perror("mq_open");
        return -1;
    }
    return mq;
}

void ipc_close(int unused) {
    mq_close(mq);
}

