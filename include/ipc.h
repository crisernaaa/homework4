int ipc_init_server();
int ipc_accept_client();   // solo para UNIX sockets
int ipc_init_client();

int ipc_send(int fd, const char *msg);
int ipc_receive(int fd, char *buf, int size);

void ipc_close(int fd);

