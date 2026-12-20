#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERVER_PORT 8080
#define SERVER_IP "127.0.0.1"
#define BUFFER_SIZE 1024

int main(void)
{
    // 1. Create a TCP socket
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket == -1)
    {
        perror("socket failed");
        return EXIT_FAILURE;
    }

    // 2. Configure the server address
    struct sockaddr_in server_address = {0};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, SERVER_IP, &server_address.sin_addr) <= 0)
    {
        perror("invalid server address");
        close(client_socket);
        return EXIT_FAILURE;
    }

    // 3. Connect to the server
    if (connect(client_socket,
                (struct sockaddr *)&server_address,
                sizeof(server_address)) == -1)
    {
        perror("connect failed");
        close(client_socket);
        return EXIT_FAILURE;
    }

    while (1)
    {
        // 4. Send a message to the server
        char message[BUFFER_SIZE];

        printf("Enter a message: ");
        if (fgets(message, sizeof(message), stdin) == NULL)
            break;

        if (message[0] == '\n')
            continue;

        if (send(client_socket, message, strlen(message), 0) == -1)
        {
            perror("send failed");
            break;
        }

        // 5. Receive the server response
        char buffer[BUFFER_SIZE];
        ssize_t bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0)
        {
            if (bytes_received == -1)
                perror("recv failed");
            break;
        }

        buffer[bytes_received] = '\0';
        printf("Server response: %s", buffer);
    }

    // 6. Close the socket
    close(client_socket);
    return EXIT_SUCCESS;
}
