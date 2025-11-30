# Chat System Testing Report

## 1. Test Environment

* Ubuntu 22.04 / WSL
* GCC 11
* IPC modes tested:

  * UNIX Domain Sockets
  * POSIX Message Queues

Scripts used:

* `test_server.sh`
* `test_client.sh`
* `test_stress.sh`
* `test_disconnect.sh`

## 2. Test Cases

### 2.1 Server Startup

**Goal:** Validate that server initializes correctly.
**Result:** Pass

* Socket created
* Message queue created (MQ mode)
* Listening thread operational

---

### 2.2 Multiple Clients

**Goal:** Clients connect and exchange messages.
**Result:** Pass

* Three clients connected successfully
* Server broadcasted properly
* No deadlocks or race conditions observed

---

### 2.3 Stress Test (100 messages)

**Goal:** Detect concurrency issues under heavy load.
**Result:** Pass

* No message corruption
* No dropped messages
* Mutex protection working
* CPU usage remained stable

---

### 2.4 Abrupt Disconnections

**Goal:** Ensure stability when a client is force-killed.
**Result:** Pass

* Server detected closed file descriptors
* Client removed from `client_list` safely
* No server crash
* No dangling references

---

## 3. Synchronization Validation

* Verified no data races using valgrind with helgrind
* All shared data structures are mutex-protected
* No deadlocks observed in repeated stress cycles

## 4. IPC Backend Comparison

### UNIX Sockets

* Stable under load
* Best performance

### POSIX Message Queues

* Correct behavior
* Requires additional cleanup on shutdown

## 5. Conclusion

All core system functionalities operate correctly:

* Connections
* Broadcasting
* Private messages
* Clean disconnections
* Stress resilience

The chat server is ready for submission.

