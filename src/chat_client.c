// chat_client.c
// Interactive chat client for homework4 server.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define PORT 8888
#define BUF_SIZE 1024

void trim(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) s[--n] = 0;
}

void print_help() {
    printf("Available commands:\n");
    printf("  /help              - Show commands\n");
    printf("  /users             - Ask for user list\n");
    printf("  /msg <user> <msg>  - Private message\n");
    printf("  /quit              - Disconnect\n");
    fflush(stdout);
}

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        exit(1);
    }

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("=== Chat Client ===\nUsername: ");
    fflush(stdout);

    char username[64];
    fgets(username, sizeof(username), stdin);
    trim(username);

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connect");
        exit(1);
    }

    char buffer[BUF_SIZE];

    // Send NAME command
    snprintf(buffer, sizeof(buffer), "NAME %s\n", username);
    send(sock, buffer, strlen(buffer), 0);

    printf("Connected to server!\n\n");
    fflush(stdout);

    fd_set fds;
    int maxfd = sock > STDIN_FILENO ? sock : STDIN_FILENO;

    while (1) {
        FD_ZERO(&fds);
        FD_SET(sock, &fds);
        FD_SET(STDIN_FILENO, &fds);

        int activity = select(maxfd + 1, &fds, NULL, NULL, NULL);
        if (activity < 0) continue;

        // Incoming message from server
        if (FD_ISSET(sock, &fds)) {
            int n = recv(sock, buffer, sizeof(buffer)-1, 0);
            if (n <= 0) {
                printf("\n[SYSTEM] Server disconnected.\n");
                break;
            }
            buffer[n] = 0;
            printf("%s", buffer);
            fflush(stdout);
        }

        // User typed something
        if (FD_ISSET(STDIN_FILENO, &fds)) {
            char input[BUF_SIZE];
            if (!fgets(input, sizeof(input), stdin)) {
                printf("[SYSTEM] Input error.\n");
                break;
            }
            trim(input);

            if (strcmp(input, "/quit") == 0) {
                printf("[SYSTEM] Goodbye!\n");
                break;
            }

            if (strcmp(input, "/help") == 0) {
                print_help();
                continue;
            }

            if (strcmp(input, "/users") == 0) {
                send(sock, "/list\n", 6, 0);
                continue;
            }

            // Private msg
            if (strncmp(input, "/msg ", 5) == 0) {
                send(sock, input, strlen(input), 0);
                char *rest = input + 5;
                char *space = strchr(rest, ' ');
                if (space) {
                    *space = 0;
                    char *target = rest;
                    char *msg = space + 1;
                    printf("[You -> %s] %s\n", target, msg);
                }
                continue;
            }

            // Normal broadcast message
            if (strlen(input) > 0) {
                send(sock, input, strlen(input), 0);
                continue;
            }
        }
    }

    close(sock);
    return 0;
}

