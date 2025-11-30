# ============================

# Chat System Makefile

# ============================

CC = gcc
CFLAGS = -Wall -Wextra -pthread -ggdb
LDFLAGS_MQ = -lrt

SRC_DIR = src
OBJ_DIR = obj

SERVER_SRC = $(SRC_DIR)/chat_server.c 
$(SRC_DIR)/ipc_sockets.c 
$(SRC_DIR)/ipc_mqueue.c 
$(SRC_DIR)/protocol.c

CLIENT_SRC = $(SRC_DIR)/chat_client.c 
$(SRC_DIR)/ipc_sockets.c 
$(SRC_DIR)/ipc_mqueue.c 
$(SRC_DIR)/protocol.c

SERVER_OBJ = $(SERVER_SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
CLIENT_OBJ = $(CLIENT_SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

SERVER_BIN = chat_server
CLIENT_BIN = chat_client

# ============================

# Default: UNIX sockets

# ============================

all: server client

server: IPC_FLAG = -DUSE_UNIX_SOCKETS
server: $(SERVER_OBJ)
$(CC) $(CFLAGS) $(SERVER_OBJ) -o $(SERVER_BIN)

client: IPC_FLAG = -DUSE_UNIX_SOCKETS
client: $(CLIENT_OBJ)
$(CC) $(CFLAGS) $(CLIENT_OBJ) -o $(CLIENT_BIN)

# ============================

# POSIX Message Queue Build

# ============================

mq: server_mq client_mq

server_mq: IPC_FLAG = -DUSE_MESSAGE_QUEUE
server_mq: $(SERVER_OBJ)
$(CC) $(CFLAGS) $(SERVER_OBJ) -o chat_server_mq $(LDFLAGS_MQ)

client_mq: IPC_FLAG = -DUSE_MESSAGE_QUEUE
client_mq: $(CLIENT_OBJ)
$(CC) $(CFLAGS) $(CLIENT_OBJ) -o chat_client_mq $(LDFLAGS_MQ)

# ============================

# Object Compilation

# ============================

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
@mkdir -p $(OBJ_DIR)
$(CC) $(CFLAGS) $(IPC_FLAG) -c $< -o $@

# ============================

# Cleaning

# ============================

clean:
rm -rf $(OBJ_DIR) *.o 
chat_server chat_client 
chat_server_mq chat_client_mq

# ============================

# Convenience

# ============================

run_server:
./chat_server

run_client:
./chat_client

.PHONY: all server client mq clean run_server run_client

