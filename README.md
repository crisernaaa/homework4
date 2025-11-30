# Chat System – Operating Systems Project

**Author:** *Cristóbal Serna*
**Course:** Operating Systems
**Environment:** Ubuntu / Linux
**IPC Methods:** UNIX Domain Sockets & POSIX Message Queues

---

## 📌 Overview

This project implements a multi-client chat system using two different Inter-Process Communication (IPC) mechanisms:

* **UNIX Domain Sockets** (default – recommended)
* **POSIX Message Queues** (optional build target)

The project consists of a server capable of handling multiple clients and a client application that allows users to send and receive messages, send private messages, list online users, and cleanly disconnect.

The IPC abstraction layer ensures the server and client can work with different IPC mechanisms without requiring major code changes.

---

## 📁 Project Structure

```
homework4/
├── src/
│   ├── chat_server.c
│   ├── chat_client.c
│   ├── ipc_sockets.c
│   ├── ipc_mqueue.c
│   ├── protocol.c
│   └── utils.c
├── include/
│   ├── chat.h
│   ├── ipc.h
│   └── message.h
├── tests/
│   ├── test_server.sh
│   ├── test_client.sh
│   ├── test_stress.sh
│   └── test_disconnect.sh
├── docs/
│   ├── PROTOCOL.md
│   ├── ARCHITECTURE.md
│   └── TESTING.md
├── Makefile
├── README.md
└── demo.mp4
```

---

## ⚙️ Features

### **Server**

* Accepts multiple simultaneous client connections
* Maintains a list of online users
* Broadcasts messages
* Handles private messages
* Removes disconnected clients
* Logs all events to console
* Supports server-side commands:

  * `/list` — Show connected users
  * `/stats` — Show message counters
  * `/kick <username>` — Remove a client
  * `/broadcast <msg>` — Server message
  * `/shutdown` — Graceful shutdown

### **Client**

* Connects to server using selected IPC method
* Sends and receives messages
* Supports client commands:

  * `/help`
  * `/users`
  * `/msg <user> <msg>`
  * `/quit`
* Automatically detects server disconnection

---

## 🛠️ Building the Project

### **Default build (UNIX Sockets)**

```bash
make
```

Produces:

* `chat_server`
* `chat_client`

### **Build using POSIX Message Queues**

```bash
make mq
```

Produces:

* `chat_server_mq`
* `chat_client_mq`

### **Clean project**

```bash
make clean
```

---

## ▶️ Running the Chat System

### 1. Start the server

```bash
./chat_server
```

### 2. Start one or more clients

```bash
./chat_client
```

### Example:

```
=== Chat Client ===
Username: alice
Connected to server!

alice> Hello everyone!
```

---

## 🧪 Testing

All test scripts are located in `tests/`.

### Start server

```bash
./tests/test_server.sh
```

### Start multiple clients

```bash
./tests/test_client.sh
```

### Stress test

```bash
./tests/test_stress.sh
```

### Forced disconnections

```bash
./tests/test_disconnect.sh
```

---

## 📄 Documentation

All documentation can be found in the `docs/` directory:

* **PROTOCOL.md** — Wire format and message protocol
* **ARCHITECTURE.md** — System design and IPC abstraction
* **TESTING.md** — Test plan and results

---

## 🧱 Requirements

* GCC
* Linux / Ubuntu
* POSIX Threads (`pthread`)
* POSIX Message Queues (`-lrt`)
* UNIX domain sockets support

---

## 🎯 Notes

* The system supports two IPC mechanisms, switchable at compile time.
* The server is fully concurrent and thread-safe (mutex-protected shared resources).
* This project demonstrates synchronization, IPC, concurrency, and OS-level resource management.

---

## ✔️ License

This project is provided for educational purposes.
Feel free to modify and extend it.

