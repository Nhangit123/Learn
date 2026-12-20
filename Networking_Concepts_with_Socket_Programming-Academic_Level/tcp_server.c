
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>
#include <errno.h>

#define SERVER_PORT 8080
#define BUFFER_SIZE 1024

int main(void)
{
    // 1. Create master socket
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (server_socket == -1)
    {
        perror("socket failed");
        return EXIT_FAILURE;
    }

    printf("[INFO] Server socket created: %d\n", server_socket);

    // Allow reusing the port after server restart
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) == -1)
    {
        perror("setsockopt failed");
        close(server_socket);
        return EXIT_FAILURE;
    }

    // 2. Configure server address
    struct sockaddr_in server_address = {0};

    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(SERVER_PORT);
    server_address.sin_addr.s_addr = INADDR_ANY;

    // 3. Bind
    if (bind(server_socket,
             (struct sockaddr *)&server_address,
             sizeof(server_address)) == -1)
    {
        perror("bind failed");
        close(server_socket);
        return EXIT_FAILURE;
    }

    printf("[INFO] Server bound to port %d\n", SERVER_PORT);

    // 4. Listen
    if (listen(server_socket, 5) == -1)
    {
        perror("listen failed");
        close(server_socket);
        return EXIT_FAILURE;
    }

    printf("[INFO] Server listening...\n");

    // 5. Initialize the master fd_set
    fd_set master_fds;
    fd_set read_fds;

    FD_ZERO(&master_fds);

    // Register the master socket
    FD_SET(server_socket, &master_fds);

    // Track the highest file descriptor
    int max_fd = server_socket;

    // 6. Main event loop
    while (1)
    {
        // select() modifies read_fds, so copy master_fds each iteration
        read_fds = master_fds;

        printf("[INFO] Waiting for socket activity...\n");

        int activity = select(max_fd + 1,
                              &read_fds,
                              NULL,
                              NULL,
                              NULL);

        if (activity == -1)
        {
            perror("select failed");
            break;
        }

        // 7. Check all monitored file descriptors
        for (int fd = 0; fd <= max_fd; fd++)
        {
            // If this fd is not set in read_fds, skip it, it mean this socket is not ready for reading
            if (!FD_ISSET(fd, &read_fds))
                continue;

            // 8. Handle new client connection
            if (fd == server_socket)
            {
                struct sockaddr_in client_address = {0};
                socklen_t client_len = sizeof(client_address);

                int client_socket = accept(
                    server_socket,
                    (struct sockaddr *)&client_address,
                    &client_len);

                if (client_socket == -1)
                {
                    perror("accept failed");
                    continue;
                }

                // FD_SET supports descriptors below FD_SETSIZE
                if (client_socket >= FD_SETSIZE)
                {
                    printf("[WARN] Client FD exceeds FD_SETSIZE\n");
                    close(client_socket);
                    continue;
                }

                char client_ip[INET_ADDRSTRLEN];

                // convert the client IP address to a string
                inet_ntop(AF_INET, &client_address.sin_addr,
                          client_ip, sizeof(client_ip));

                printf("[INFO] New client: %s:%d, FD=%d\n",
                       client_ip,
                       ntohs(client_address.sin_port), // convert the port number from network byte order to host byte order
                       client_socket);

                // Register new client socket to master_fds
                FD_SET(client_socket, &master_fds);

                if (client_socket > max_fd)
                    max_fd = client_socket;
            }
            else
            {
                // 9. Handle readable client socket: receive data
                char buffer[BUFFER_SIZE];

                ssize_t bytes_received = recv(
                    fd,
                    buffer,
                    sizeof(buffer) - 1,
                    0);

                if (bytes_received <= 0)
                {
                    if (bytes_received == 0)
                    {
                        printf("[INFO] Client FD=%d disconnected\n", fd);
                    }
                    else
                    {
                        perror("recv failed");
                    }

                    // Remove disconnected client
                    close(fd);
                    FD_CLR(fd, &master_fds);

                    // Recalculate max_fd if necessary
                    if (fd == max_fd)
                    {
                        while (max_fd >= 0 &&
                               !FD_ISSET(max_fd, &master_fds))
                        {
                            max_fd--;
                        }
                    }

                    continue;
                }

                buffer[bytes_received] = '\0';

                printf("[INFO] Received from FD=%d (%zd bytes): %s\n",
                       fd, bytes_received, buffer);

                // 10. Send response to this client
                const char *message = "Hello from server!\n";
                size_t message_len = strlen(message);
                size_t total_sent = 0;

                while (total_sent < message_len)
                {
                    ssize_t bytes_sent = send(
                        fd,
                        message + total_sent,
                        message_len - total_sent,
                        MSG_NOSIGNAL);

                    if (bytes_sent == -1)
                    {
                        if (errno == EINTR)
                            continue;

                        perror("send failed");
                        break;
                    }

                    total_sent += bytes_sent;
                }

                if (total_sent == message_len)
                {
                    printf("[INFO] Response sent to FD=%d\n", fd);
                }
                else
                {
                    close(fd);
                    FD_CLR(fd, &master_fds);

                    if (fd == max_fd)
                    {
                        while (max_fd >= 0 &&
                               !FD_ISSET(max_fd, &master_fds))
                        {
                            max_fd--;
                        }
                    }
                }
            }
        }
    }

    // Cleanup
    for (int fd = 0; fd <= max_fd; fd++)
    {
        if (FD_ISSET(fd, &master_fds))
            close(fd);
    }

    return EXIT_SUCCESS;
}
