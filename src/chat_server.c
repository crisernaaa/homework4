// chat_server.c
// Simple multi-client chat server using TCP + select()
// Admin commands read from stdin
// Protocol: upon connect client MUST send: NAME <username>\n
// Messages:
//  - Broadcast: any line not starting with /msg is broadcast to all
//  - Private: /msg <user> <message>
// Server commands (typed into server terminal):
//  - /list
//  - /stats
//  - /kick <username>
//  - /shutdown
//  - /broadcast <msg>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <ctype.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <time.h>
#include <semaphore.h>
#include <stdarg.h>

#ifdef USE_UNIX_SOCKETS
#include "ipc_sockets.c"
#endif

#ifdef USE_MESSAGE_QUEUE
#include "ipc_mq.c"
#endif

#define PORT 8888
#define MAX_CLIENTS 100
#define BUF_SIZE 1024
#define NAME_LEN 32
#define MAX_RECIPIENTS MAX_CLIENTS

/* --- Synchronization primitives --- */
sem_t client_list_mutex;
sem_t broadcast_mutex;

/* --- Data structures --- */
typedef struct {
    int fd;
    char name[NAME_LEN];
    struct sockaddr_in addr;
    int active;
} client_t;

client_t clients[MAX_CLIENTS];
int total_messages = 0;

/* --- Utility: logging --- */
void log_server(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    printf("%s\n", buf);
    fflush(stdout);
}

/* --- Safe semaphore helpers (handle EINTR) --- */
void safe_wait(sem_t *sem) {
    while (1) {
        if (sem_wait(sem) == 0) return;
        if (errno == EINTR) continue;
        perror("sem_wait");
        exit(EXIT_FAILURE);
    }
}

void safe_post(sem_t *sem) {
    while (1) {
        if (sem_post(sem) == 0) return;
        if (errno == EINTR) continue;
        perror("sem_post");
        exit(EXIT_FAILURE);
    }
}

/* --- Client list initialization --- */
void init_clients() {
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        clients[i].fd = -1;
        clients[i].active = 0;
        clients[i].name[0] = '\0';
    }
}

/* --- Thread-safe client operations --- */
int add_client_safe(int fd, struct sockaddr_in *addr) {
    safe_wait(&client_list_mutex);
    int idx = -1;
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (!clients[i].active) {
            clients[i].fd = fd;
            clients[i].addr = *addr;
            clients[i].active = 1;
            clients[i].name[0] = '\0';
            idx = i;
            break;
        }
    }
    safe_post(&client_list_mutex);
    return idx;
}

void remove_client_safe_by_index(int idx) {
    if (idx < 0 || idx >= MAX_CLIENTS) return;
    safe_wait(&client_list_mutex);
    if (!clients[idx].active) {
        safe_post(&client_list_mutex);
        return;
    }
    int fd = clients[idx].fd;
    char name_buf[NAME_LEN];
    strncpy(name_buf, clients[idx].name, NAME_LEN);
    name_buf[NAME_LEN-1] = '\0';

    clients[idx].fd = -1;
    clients[idx].active = 0;
    clients[idx].name[0] = '\0';
    safe_post(&client_list_mutex);

    if (fd >= 0) close(fd);
    log_server("[INFO] Client '%s' disconnected", name_buf[0] ? name_buf : "unknown");
}

int find_client_by_name_safe(const char *name) {
    int found = -1;
    safe_wait(&client_list_mutex);
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i].active && clients[i].name[0] && strcmp(clients[i].name, name) == 0) {
            found = i;
            break;
        }
    }
    safe_post(&client_list_mutex);
    return found;
}

int count_active_clients_safe() {
    int c = 0;
    safe_wait(&client_list_mutex);
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i].active && clients[i].name[0]) c++;
    }
    safe_post(&client_list_mutex);
    return c;
}

/* --- I/O helpers --- */
void send_to_fd(int fd, const char *msg) {
    if (fd < 0) return;
    ssize_t n;
    size_t left = strlen(msg);
    const char *p = msg;
    while (left > 0) {
        n = send(fd, p, left, 0);
        if (n <= 0) {
            if (errno == EINTR) continue;
            break;
        }
        left -= n;
        p += n;
    }
}

/* --- Broadcast: safe implementation (no long lock held) --- */
void broadcast_message_safe(const char *from, const char *msg, int except_fd) {
    // Build message
    char out[BUF_SIZE + 128];
    if (from && strcmp(from, "SERVER") != 0)
        snprintf(out, sizeof(out), "[MSG] %s -> ALL: %s\n", from, msg);
    else
        snprintf(out, sizeof(out), "[MSG] SERVER -> ALL: %s\n", msg);

    // Copy recipients under lock to avoid races and long-held lock while sending
    int fds[MAX_RECIPIENTS];
    int nf = 0;

    safe_wait(&client_list_mutex);
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i].active && clients[i].fd != except_fd && clients[i].name[0]) {
            fds[nf++] = clients[i].fd;
        }
    }
    safe_post(&client_list_mutex);

    // Logging and sending should be protected to avoid interleaved broadcasts
    safe_wait(&broadcast_mutex);
    if (from && strcmp(from, "SERVER") != 0)
        printf("%s", out);
    else
        printf("[SERVER] %s", out);
    for (int i = 0; i < nf; ++i) {
        send_to_fd(fds[i], out);
    }
    fflush(stdout);
    safe_post(&broadcast_mutex);
}

/* --- Private message: finds recipient then sends --- */
void private_message_safe(const char *from, const char *to, const char *msg) {
    int idx = find_client_by_name_safe(to);
    char out[BUF_SIZE + 128];
    snprintf(out, sizeof(out), "[MSG] %s -> %s: %s\n", from, to, msg);

    // Log under broadcast_mutex to keep message logs ordered
    safe_wait(&broadcast_mutex);
    printf("%s", out);
    fflush(stdout);
    safe_post(&broadcast_mutex);

    if (idx >= 0) {
        // we can safely read fd without lock because the fd could change after we read it;
        // but that's acceptable: send_to_fd will fail if closed.
        int fd;
        safe_wait(&client_list_mutex);
        fd = clients[idx].fd;
        safe_post(&client_list_mutex);
        if (fd >= 0) send_to_fd(fd, out);
    }
}

/* --- Handle messages from a client (uses safe ops) --- */
void handle_client_message(int idx, char *buffer) {
    int fd;
    // Trim newline
    size_t len = strlen(buffer);
    while (len && (buffer[len-1] == '\n' || buffer[len-1] == '\r')) { buffer[--len] = '\0'; }

    // Get fd safely
    safe_wait(&client_list_mutex);
    fd = clients[idx].fd;
    int name_empty = (clients[idx].name[0] == '\0');
    safe_post(&client_list_mutex);

    if (name_empty) {
        // Expect: NAME <username>
        if (strncmp(buffer, "NAME ", 5) == 0) {
            char *name = buffer + 5;
            if (strlen(name) == 0 || strlen(name) >= NAME_LEN) {
                send_to_fd(fd, "ERROR: invalid name\n");
                remove_client_safe_by_index(idx);
                return;
            }
            // check uniqueness
            if (find_client_by_name_safe(name) >= 0) {
                send_to_fd(fd, "ERROR: name already in use\n");
                remove_client_safe_by_index(idx);
                return;
            }
            safe_wait(&client_list_mutex);
            strncpy(clients[idx].name, name, NAME_LEN-1);
            clients[idx].name[NAME_LEN-1] = '\0';
            safe_post(&client_list_mutex);

            log_server("[INFO] Client '%s' connected (FD: %d)", name, fd);
            char welcome[128];
            snprintf(welcome, sizeof(welcome), "[SERVER] Welcome, %s!\n", name);
            send_to_fd(fd, welcome);
            return;
        } else {
            send_to_fd(fd, "ERROR: first message must be: NAME <username>\n");
            remove_client_safe_by_index(idx);
            return;
        }
    }

    // At this point we have a valid username
    if (strlen(buffer) == 0) return;

    // Check for private message: starts with "/msg <user> <text>"
    if (strncmp(buffer, "/msg ", 5) == 0) {
        char *rest = buffer + 5;
        char *space = strchr(rest, ' ');
        if (!space) {
            send_to_fd(fd, "Usage: /msg <user> <message>\n");
            return;
        }
        *space = '\0';
        char *target = rest;
        char *msg = space + 1;

        // get sender name
        char sender[NAME_LEN];
        safe_wait(&client_list_mutex);
        strncpy(sender, clients[idx].name, NAME_LEN);
        sender[NAME_LEN-1] = '\0';
        safe_post(&client_list_mutex);

        private_message_safe(sender, target, msg);
        total_messages++;
        return;
    }

    // Check for client asking for /list (optional)
    if (strcmp(buffer, "/list") == 0) {
        // send list to this client
        char tmp[BUF_SIZE];
        int n = count_active_clients_safe();
        snprintf(tmp, sizeof(tmp), "[SERVER] Active users (%d):\n", n);
        send_to_fd(fd, tmp);
        safe_wait(&client_list_mutex);
        for (int i = 0; i < MAX_CLIENTS; ++i) {
            if (clients[i].active && clients[i].name[0]) {
                snprintf(tmp, sizeof(tmp), " - %s\n", clients[i].name);
                send_to_fd(fd, tmp);
            }
        }
        safe_post(&client_list_mutex);
        return;
    }

    // Otherwise broadcast
    // get sender name
    char sender[NAME_LEN];
    safe_wait(&client_list_mutex);
    strncpy(sender, clients[idx].name, NAME_LEN);
    sender[NAME_LEN-1] = '\0';
    safe_post(&client_list_mutex);

    broadcast_message_safe(sender, buffer, -1);
    total_messages++;
}

/* --- Main server loop --- */
int main() {
    int listen_fd, new_fd, maxfd, activity, valread;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addrlen;

    fd_set readfds;

    /* initialize semaphores */
    if (sem_init(&client_list_mutex, 0, 1) == -1) {
        perror("sem_init client_list_mutex");
        exit(EXIT_FAILURE);
    }
    if (sem_init(&broadcast_mutex, 0, 1) == -1) {
        perror("sem_init broadcast_mutex");
        sem_destroy(&client_list_mutex);
        exit(EXIT_FAILURE);
    }

    init_clients();

    /* Create listening socket */
    if ((listen_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        goto cleanup_sems;
    }

    /* Allow reuse */
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(listen_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(listen_fd);
        goto cleanup_sems;
    }

    if (listen(listen_fd, 10) < 0) {
        perror("listen");
        close(listen_fd);
        goto cleanup_sems;
    }

    printf("[SERVER] Chat server started on port %d\n", PORT);
    printf("[SERVER] Using IPC method: UNIX_SOCKETS\n");
    fflush(stdout);

    int running = 1;

    while (running) {
        FD_ZERO(&readfds);
        FD_SET(listen_fd, &readfds);
        FD_SET(STDIN_FILENO, &readfds); // server commands via stdin
        maxfd = (listen_fd > STDIN_FILENO) ? listen_fd : STDIN_FILENO;

        safe_wait(&client_list_mutex);
        for (int i = 0; i < MAX_CLIENTS; ++i) {
            if (clients[i].active) {
                FD_SET(clients[i].fd, &readfds);
                if (clients[i].fd > maxfd) maxfd = clients[i].fd;
            }
        }
        safe_post(&client_list_mutex);

        activity = select(maxfd + 1, &readfds, NULL, NULL, NULL);
        if (activity < 0 && errno != EINTR) {
            perror("select");
            break;
        }

        /* Incoming connection */
        if (FD_ISSET(listen_fd, &readfds)) {
            addrlen = sizeof(client_addr);
            if ((new_fd = accept(listen_fd, (struct sockaddr*)&client_addr, &addrlen)) < 0) {
                perror("accept");
            } else {
                int idx = add_client_safe(new_fd, &client_addr);
                if (idx < 0) {
                    send_to_fd(new_fd, "Server full\n");
                    close(new_fd);
                } else {
                    /* ask for name */
                    send_to_fd(new_fd, "Please identify: NAME <yourname>\n");
                    /* do not log connected until name provided */
                }
            }
        }

        /* Server commands from stdin */
        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            char cmdbuf[BUF_SIZE];
            if (fgets(cmdbuf, sizeof(cmdbuf), stdin) == NULL) {
                /* EOF on stdin -> treat as shutdown */
                running = 0;
                break;
            }
            /* trim newline */
            size_t ln = strlen(cmdbuf);
            if (ln && (cmdbuf[ln-1] == '\n' || cmdbuf[ln-1] == '\r')) cmdbuf[ln-1] = '\0';

            if (strncmp(cmdbuf, "/list", 5) == 0) {
                printf("[SERVER] Active users (%d):\n", count_active_clients_safe());
                safe_wait(&client_list_mutex);
                for (int i = 0; i < MAX_CLIENTS; ++i) {
                    if (clients[i].active && clients[i].name[0]) {
                        printf(" - %s (FD: %d)\n", clients[i].name, clients[i].fd);
                    }
                }
                safe_post(&client_list_mutex);
                fflush(stdout);

            } else if (strncmp(cmdbuf, "/stats", 6) == 0) {
                printf("[INFO] Total messages: %d, Active users: %d\n", total_messages, count_active_clients_safe());
                fflush(stdout);

            } else if (strncmp(cmdbuf, "/kick ", 6) == 0) {
                char *name = cmdbuf + 6;
                int idx = find_client_by_name_safe(name);
                if (idx >= 0) {
                    send_to_fd(clients[idx].fd, "[SERVER] You have been kicked by admin.\n");
                    remove_client_safe_by_index(idx);
                } else {
                    printf("[SERVER] No such user: %s\n", name);
                }
                fflush(stdout);

            } else if (strncmp(cmdbuf, "/shutdown", 9) == 0) {
                printf("[SERVER] Shutting down gracefully\n");
                broadcast_message_safe("SERVER", "Server is shutting down", -1);
                /* close clients safely */
                safe_wait(&client_list_mutex);
                for (int i = 0; i < MAX_CLIENTS; ++i) {
                    if (clients[i].active) {
                        close(clients[i].fd);
                        clients[i].active = 0;
                        clients[i].fd = -1;
                        clients[i].name[0] = '\0';
                    }
                }
                safe_post(&client_list_mutex);
                running = 0;

            } else if (strncmp(cmdbuf, "/broadcast ", 11) == 0) {
                char *msg = cmdbuf + 11;
                broadcast_message_safe("SERVER", msg, -1);

            } else if (strlen(cmdbuf) == 0) {
                /* ignore empty */

            } else {
                printf("[SERVER] Unknown command\n");
                fflush(stdout);
            }
        }

        /* Message from clients */
        // iterate snapshot safely to avoid race with add/remove
        safe_wait(&client_list_mutex);
        int active_idxs[MAX_CLIENTS];
        int na = 0;
        for (int i = 0; i < MAX_CLIENTS; ++i) {
            if (clients[i].active) {
                active_idxs[na++] = i;
            }
        }
        safe_post(&client_list_mutex);

        for (int j = 0; j < na; ++j) {
            int i = active_idxs[j];
            int fd;
            safe_wait(&client_list_mutex);
            fd = clients[i].fd;
            safe_post(&client_list_mutex);

            if (FD_ISSET(fd, &readfds)) {
                char buffer[BUF_SIZE];
                valread = recv(fd, buffer, sizeof(buffer)-1, 0);
                if (valread <= 0) {
                    /* disconnected */
                    remove_client_safe_by_index(i);
                } else {
                    buffer[valread] = '\0';
                    handle_client_message(i, buffer);
                }
            }
        }
    } /* end main loop */

    close(listen_fd);

cleanup_sems:
    sem_destroy(&client_list_mutex);
    sem_destroy(&broadcast_mutex);

    printf("[SERVER] Exited\n");
    return 0;
}

