# Chat System Architecture

## 1. System Overview

The chat system consists of:

* A **multithreaded server**
* Multiple **clients**
* An interchangeable **IPC backend** (UNIX sockets or POSIX message queues)

All clients communicate through the server, which handles:

* Broadcasting
* Private messaging
* User connection/disconnection
* Synchronization

## 2. Components

### 2.1 Server

Responsibilities:

* Accept new clients
* Maintain a synchronized `client_list`
* Dispatch messages (broadcast/private)
* Detect disconnections
* Protect shared resources with mutexes
* Manage IPC-specific send/receive operations

### 2.2 Client

Responsibilities:

* Connect to the server via selected IPC mechanism
* Send user messages
* Receive messages in a dedicated listener thread
* Handle server-side disconnect events

## 3. Synchronization

The server uses:

* `sem_t *client_list_mutex`
* `sem_t *message_queue_mutex`

All modifications to:

* client list
* message queues
* IPC write operations

must be wrapped in `sem_wait()` / `sem_post()`.

## 4. IPC Abstraction Layer

The project includes an `ipc.h` interface with implementations:

* `ipc_sockets.c`
* `ipc_mqueue.c`

Both expose:

```
ipc_init()
ipc_send()
ipc_receive()
ipc_close()
```

This allows switching the backend at compile time using:

```
-DUSE_UNIX_SOCKETS
-DUSE_MESSAGE_QUEUE
```

## 5. Threading Model

Server:

* Main thread: accepts new clients
* One thread per client: listens to incoming messages

Client:

* Main thread: sends messages
* Secondary thread: receives messages

## 6. Error Tolerance

* EINTR-safe loops for syscalls
* Dead client detection
* Cleanup on SIGINT
* All resources removed on exit (sockets, queues, semaphores)

