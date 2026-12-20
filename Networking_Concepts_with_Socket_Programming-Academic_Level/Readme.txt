# TCP Server in C Using `select()` and `fd_set`

## 1. Project Overview

This project implements a TCP server in C using the Linux socket API and I/O multiplexing with `select()`.

The server can:
- Listen for incoming TCP connections on port `8080`.
- Accept multiple client connections.
- Monitor multiple sockets simultaneously using `select()`.
- Receive messages from connected clients.
- Send a response (`Hello from server!`) to each client.
- Detect client disconnections and clean up resources.
- Handle multiple clients in a single-threaded event loop.

### Technologies

- Language: C
- Operating System: Linux
- Network Protocol: TCP / IPv4
- I/O Multiplexing: `select()`
- Testing Tools: Netcat (`nc`), `ss`

---

## 2. Project Structure

```text
tcp_server/
├── server.c
└── README.md
```

| File | Description |
|---|---|
| `server.c` | TCP server implementation |
| `README.md` | Project documentation |

---

## 3. Server Architecture

The server uses three important components:

### 3.1 Server Socket

The server socket is responsible for listening for new client connections.

```c
int server_socket = socket(AF_INET, SOCK_STREAM, 0);
```

Socket configuration:

```c
server_address.sin_family = AF_INET;
server_address.sin_port = htons(SERVER_PORT);
server_address.sin_addr.s_addr = INADDR_ANY;
```

The server then calls:

1. `bind()` – Assign an IP address and port.
2. `listen()` – Start listening for incoming connections.
3. `accept()` – Accept a new client connection.

### 3.2 File Descriptor Sets

The project uses two `fd_set` variables.

```c
fd_set master_fds;
fd_set read_fds;
```

**master_fds**

Stores all socket file descriptors that the server wants to monitor.

For example:

```text
master_fds = {3, 4, 5}

FD 3: Server socket
FD 4: Client A
FD 5: Client B
```

**read_fds**

A temporary copy of `master_fds`, passed to `select()`.

After `select()` returns, it contains only the file descriptors that are ready for reading.

Example:

```text
Before select():

master_fds = {3, 4, 5}
read_fds   = {3, 4, 5}

After select():

master_fds = {3, 4, 5}
read_fds   = {4}
```

Only FD 4 is ready to read.

Important macros:

| Macro | Description |
|---|---|
| `FD_ZERO()` | Clear all descriptors in a set |
| `FD_SET()` | Add a descriptor to a set |
| `FD_CLR()` | Remove a descriptor from a set |
| `FD_ISSET()` | Check whether a descriptor belongs to a set |

### 3.3 max_fd

```c
int max_fd = server_socket;
```

Tracks the highest file descriptor currently monitored.

When a new client connects:

```c
if (client_socket > max_fd)
    max_fd = client_socket;
```

When the client with the highest FD disconnects, the server recalculates `max_fd`.

`select()` requires the highest descriptor plus one:

```c
select(max_fd + 1, &read_fds, NULL, NULL, NULL);
```

---

## 4. Server Execution Flow

### Overview

```text
                  START
                    |
                    v
              socket()
                    |
                    v
             setsockopt()
                    |
                    v
                bind()
                    |
                    v
                listen()
                    |
                    v
          Initialize master_fds
          Add server_socket
                    |
                    v
              MAIN LOOP
                    |
                    v
          read_fds = master_fds
                    |
                    v
                 select()
                    |
                    v
         Scan FD 0 to max_fd
                    |
                    v
          Is FD ready to read?
              /         \
            NO           YES
            |             |
          Skip       fd == server_socket?
                       /       \
                     YES        NO
                      |          |
                    accept()    recv()
                      |          |
                  FD_SET()    Client disconnected?
                      |         /       \
                  Update      YES        NO
                  max_fd       |          |
                              FD_CLR()  Print message
                              close()      |
                                        send()
                                          |
                                          v
                                    Next FD
                                          |
                                          v
                                    MAIN LOOP
```

### Step-by-step explanation

**Step 1: Create the server socket**

```c
socket(AF_INET, SOCK_STREAM, 0);
```

Creates an IPv4 TCP socket.

**Step 2: Configure socket options**

```c
setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR,
           &opt, sizeof(opt));
```

Allows the server to reuse its local address after a restart, subject to the normal TCP socket rules.

**Step 3: Configure the server address**

```c
server_address.sin_family = AF_INET;
server_address.sin_port = htons(SERVER_PORT);
server_address.sin_addr.s_addr = INADDR_ANY;
```

- `AF_INET`: IPv4.
- `htons()`: Convert port to network byte order.
- `INADDR_ANY`: Listen on all available local IPv4 interfaces.

**Step 4: Bind and listen**

```c
bind(server_socket, ...);
listen(server_socket, 5);
```

Associates the socket with port 8080 and starts listening.

**Step 5: Initialize fd_set**

```c
FD_ZERO(&master_fds);
FD_SET(server_socket, &master_fds);

int max_fd = server_socket;
```

Initially, only the server socket is monitored.

**Step 6: Prepare the read set**

```c
read_fds = master_fds;
```

This is necessary because `select()` modifies the descriptor sets passed to it.

We restore the original monitoring list before every call.

**Step 7: Wait for socket activity**

```c
int activity = select(
    max_fd + 1,
    &read_fds,
    NULL,
    NULL,
    NULL
);
```

The server waits until at least one monitored socket is ready to read.

**Step 8: Identify ready sockets**

```c
for (int fd = 0; fd <= max_fd; fd++)
{
    if (!FD_ISSET(fd, &read_fds))
        continue;
}
```

Scans the descriptor range and skips sockets that are not ready.

**Step 9: Handle new connections**

```c
if (fd == server_socket)
{
    int client_socket = accept(server_socket, ...);

    FD_SET(client_socket, &master_fds);

    if (client_socket > max_fd)
        max_fd = client_socket;
}
```

If the listening socket is ready, a new connection is waiting. The server accepts it and adds its descriptor to the monitoring set.

**Step 10: Handle existing clients**

```c
else
{
    ssize_t bytes_received = recv(fd, buffer,
                                  sizeof(buffer) - 1, 0);
}
```

If the ready descriptor is not the server socket, it belongs to an existing client.

The server receives data and sends a response.

**Step 11: Handle client disconnection**

```c
if (bytes_received <= 0)
{
    close(fd);
    FD_CLR(fd, &master_fds);
}
```

- `recv() == 0`: Client disconnected gracefully.
- `recv() == -1`: Receive error.

The server removes the descriptor from the monitoring set and closes it.

**Step 12: Send response**

```c
send(fd, message, message_len, MSG_NOSIGNAL);
```

The server responds with:

```text
Hello from server!
```

The implementation uses a loop to handle partial sends.

---

## 5. How to Build and Run

### Requirements

Install GCC and Netcat:

```bash
sudo apt update
sudo apt install build-essential netcat-openbsd
```

### Compile

```bash
make
```

### Run the server

```bash
./tcp_server
```

## 6. How to Test

### Step 1: Connect a client

Terminal 2:

```bash
nc 127.0.0.1 8080
```

Type:

```text
Hello server
```

Expected response:

```text
Hello from server!
```

### Step 2: Test multiple clients

Open Terminal 3 and Terminal 4:

```bash
nc 127.0.0.1 8080
```

Send messages from all three clients.

Verify that:
- Multiple clients can connect simultaneously.
- Each client receives `Hello from server!`.
- The server continues running when clients disconnect.

### Step 3: Test disconnection

Press `Ctrl + C` in one client terminal.

Check the server output:

```text
[INFO] Client FD=4 disconnected
```

Verify that other clients can still communicate with the server.


