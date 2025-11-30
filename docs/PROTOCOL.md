# Chat System Message Protocol

## 1. Overview

This document defines the communication protocol between the chat server and all connected clients.
It applies to both IPC backends:

* UNIX domain sockets
* POSIX message queues

## 2. Message Structure

All messages exchanged in the system follow the structure:

```
struct message {
    long type;          // 1 = broadcast, 2 = private, 3 = control
    int from_pid;
    int to_pid;
    char username[32];
    char text[256];
};
```

### 2.1 Types

| Type | Meaning                                                     |
| ---- | ----------------------------------------------------------- |
| 1    | Broadcast message to all clients                            |
| 2    | Private message to a specific client                        |
| 3    | Control message (join/leave notifications, server shutdown) |

### 2.2 Broadcast Messages

Sent from a client to the server, then forwarded to all clients.

### 2.3 Private Messages

The field `to_pid` identifies the target client.

### 2.4 Control Messages

Examples:

* User joined
* User disconnected
* Server shutting down

## 3. Message Encoding

### UNIX Sockets

Messages are sent as raw binary structures.

### POSIX Message Queues

Messages are sent using:

```
mq_send(queue, (char*)&msg, sizeof(msg), priority);
```

## 4. Error Handling

* Clients must gracefully handle server disconnections.
* Server must detect dead clients and remove them.
* EINTR is handled with retry loops.
* All shared resources use mutex-protected access.

## 5. Example

```
type = 1
from_pid = 1234
username = "Alice"
text = "Hello everyone!"
```

