CC = gcc
TARGET_SERVER = tcp_server
TARGET_CLIENT = tcp_client
SOURCE_SERVER = tcp_server.c
SOURCE_CLIENT = tcp_client.c

server:
	$(CC) $(SOURCE_SERVER) -o $(TARGET_SERVER)
client:
	$(CC) $(SOURCE_CLIENT) -o $(TARGET_CLIENT)
clean:
	rm -f $(TARGET_SERVER) $(TARGET_CLIENT)