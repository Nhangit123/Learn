# TCP Client and Server in C

This project contains a simple IPv4 TCP client and server written in C for Linux.

The server listens on port `8080`, accepts multiple clients, receives messages, and sends each message back with the prefix `Server received:`. The server uses `select()` to monitor the listening socket and all connected client sockets.

The client connects to `127.0.0.1:8080`, reads messages from the terminal, sends them to the server, and prints the server response.

## Project files

| File | Description |
|---|---|
| `tcp_server.c` | TCP server using `select()` and `fd_set` |
| `tcp_client.c` | Interactive TCP client |
| `Makefile` | Build and clean commands |

## Server flow

1. Create an IPv4 TCP socket.
2. Enable address reuse with `SO_REUSEADDR`.
3. Bind the socket to port `8080` on all local interfaces.
4. Listen for incoming connections.
5. Add the server socket to an `fd_set`.
6. Use `select()` to wait for activity.
7. Accept new clients when the server socket is ready.
8. Receive and respond to messages from connected clients.
9. Remove and close clients when they disconnect.

For every received message, the server sends:

```text
Server received: <client message>
```

## Client flow

1. Create an IPv4 TCP socket.
2. Connect to `127.0.0.1` on port `8080`.
3. Read a message using `fgets()`.
4. Ignore empty lines.
5. Send the message to the server.
6. Receive and display the server response.
7. Repeat until the input ends or the connection closes.

## Build

From this directory, build the server and client separately:

```bash
make server
make client
```

Remove the compiled programs with:

```bash
make clean
```

## Run

Open two terminals in this directory.

In the first terminal, start the server:

```bash
./tcp_server
```

In the second terminal, start the client:

```bash
./tcp_client
```

Type a message in the client terminal and press Enter. The server displays the received message and the client displays the response.

Press `Ctrl+D` in the client terminal to end input and close the connection.
