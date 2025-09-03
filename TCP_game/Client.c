#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

#define ServerPort 1234
#define MAX_MSG_LEN 1024
#define USERNAME_MAX_LEN 20

void send_message(SOCKET socket) {
    char msg[MAX_MSG_LEN];

    while (1) {
        fgets(msg, MAX_MSG_LEN, stdin);
        send(socket, msg, strlen(msg), 0);
    }
}

void receive_message(SOCKET socket) {
    char msg[MAX_MSG_LEN];

    while (1) {
        int bytes_received = recv(socket, msg, MAX_MSG_LEN, 0);
        if (bytes_received <= 0) {
            printf("Server disconnected.\n");
            break;
        }
        msg[bytes_received] = '\0';
        printf("%s\n", msg);
    }
}

int main() {
    WSADATA wsa;
    SOCKET client_socket;
    struct sockaddr_in server;
    char username[USERNAME_MAX_LEN];

    printf("Enter your username: ");
    fgets(username, USERNAME_MAX_LEN, stdin);
    // Remove the newline character at the end of the username
    username[strcspn(username, "\n")] = '\0';

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed.\n");
        return 1;
    }

    if ((client_socket = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("Could not create socket.\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(ServerPort);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(client_socket, (struct sockaddr *)&server, sizeof(server)) < 0) {
        printf("Connect failed.\n");
        return 1;
    }

    printf("Connected to server.\n");

    // Send the username to the server
    send(client_socket, username, strlen(username), 0);

    // Create threads for sending and receiving messages
    CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)send_message, (LPVOID)client_socket, 0, NULL);
    CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)receive_message, (LPVOID)client_socket, 0, NULL);

    // Wait for the threads to finish
    WaitForSingleObject(GetCurrentThread(), INFINITE);

    closesocket(client_socket);
    WSACleanup();

    return 0;
}
