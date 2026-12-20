#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    // Create a socket
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (server_socket == -1)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    printf("[INFO] Socket created successfully\n");

    // Configure server address
    struct sockaddr_in server_address = {0};

    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(8080);
    server_address.sin_addr.s_addr = INADDR_ANY;

    // Bind the socket
    int bind_status = bind(server_socket,
                           (struct sockaddr *)&server_address,
                           sizeof(server_address));

    if (bind_status == -1)
    {
        perror("Socket binding failed");
        close(server_socket);
        return EXIT_FAILURE;
    }

    printf("[INFO] Socket bound successfully\n");

    // Listen for incoming connections
    int listen_status = listen(server_socket, 5);

    if (listen_status == -1)
    {
        perror("Listening failed");
        close(server_socket);
        return EXIT_FAILURE;
    }

    printf("[INFO] Listening for incoming connections\n");

    while (1)
    {
        // Accept incoming connection
        struct sockaddr_in client_address = {0};
        socklen_t client_address_len = sizeof(client_address);

        int client_socket = accept(server_socket,
                                   (struct sockaddr *)&client_address,
                                   &client_address_len);

        if (client_socket == -1)
        {
            perror("Accepting connection failed");
            continue;
        }

        printf("[INFO] Connection accepted from %s:%d\n",
               inet_ntoa(client_address.sin_addr),
               ntohs(client_address.sin_port));

        // Receive data from the client
        char buffer[1024];

        ssize_t bytes_received = recv(client_socket,
                                      buffer,
                                      sizeof(buffer) - 1,
                                      0);

        if (bytes_received == -1)
        {
            perror("Receiving data failed");
        }
        else if (bytes_received == 0)
        {
            printf("[INFO] Client disconnected\n");
        }
        else
        {
            buffer[bytes_received] = '\0';

            printf("[INFO] Received %zd bytes: %s\n",
                   bytes_received, buffer);

            // Send a response back to the client
            const char *message = "Hello from server!";

            ssize_t bytes_sent = sendto(client_socket,
                                        message,
                                        strlen(message),
                                        0,
                                        NULL,
                                        0);

            if (bytes_sent == -1)
            {
                perror("Sending response failed");
            }
            else
            {
                printf("[INFO] Sent %zd bytes\n", bytes_sent);
            }
        }

        // Close the client socket
        close(client_socket);
        printf("[INFO] Client socket closed\n");
    }

    close(server_socket);

    return EXIT_SUCCESS;
}