#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>
#include <unordered_map>

#define MAX_CLIENTS 10
#define MAX_CLIENT_NAME_LEN 20
#define MAX_MSG_LEN 1024

typedef struct {
    SOCKET socket;
    int isloggedin;
} ClientInfo;

std::unordered_map<SOCKET, std::string> client_names;
ClientInfo clients[MAX_CLIENTS];
int client_count = 0;
int CLIENT_COUNT = 0; // Initialize client count

void handle_client(SOCKET client_socket) {
    char buffer[MAX_MSG_LEN];

    while (1) {
        int bytes_received = recv(client_socket, buffer, MAX_MSG_LEN, 0);
        if (bytes_received <= 0) {
            // Client disconnected
            printf("%s disconnected from server.\n", client_names[client_socket].c_str());
            client_names.erase(client_socket);
            closesocket(client_socket);
            break; // Exit the loop if the client disconnects
        }

        buffer[bytes_received] = '\0';
        printf("%s: %s\n", client_names[client_socket].c_str(), buffer);

        if (strcmp(buffer, "logout") == 0) {
            client_names.erase(client_socket);
            closesocket(client_socket);
            break; // Exit the loop if the client logs out
        }

        // Broadcast the message to all clients except the sender
        for (int i = 0; i < client_count; i++) {
            if (clients[i].socket != client_socket) {
                send(clients[i].socket, client_names[client_socket].c_str(), client_names[client_socket].length(), 0);
                send(clients[i].socket, ": ", 2, 0);
                send(clients[i].socket, buffer, strlen(buffer), 0);
            }
        }
    }
}

int main() {
    WSADATA wsa;
    SOCKET server_socket, client_socket;
    struct sockaddr_in server, client;
    int c;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed.\n");
        return 1;
    }

    if ((server_socket = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("Could not create socket.\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(1234);

    if (bind(server_socket, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR) {
        printf("Bind failed.\n");
        return 1;
    }

    listen(server_socket, 5);

    printf("Waiting for connections...\n");

    while (1) {
        c = sizeof(struct sockaddr_in);
        client_socket = accept(server_socket, (struct sockaddr *)&client, &c);
        if (client_socket == INVALID_SOCKET) {
            printf("Accept failed.\n");
            return 1;
        }

        // Generate a unique username for the client based on CLIENT_COUNT
        char username[MAX_CLIENT_NAME_LEN];
        sprintf(username, "client%d", CLIENT_COUNT + 1);

        // Increment CLIENT_COUNT for the next client
        CLIENT_COUNT++;

        // Add client socket and username to the map
        client_names[client_socket] = std::string(username);

        printf("%s connected to server.\n", username);

        // Create a new thread to handle the client
        handle_client(client_socket);
    }

    closesocket(server_socket);
    WSACleanup();

    return 0;
}
