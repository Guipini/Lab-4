/*
 * timedDelayThreads.c - Multithreaded Server
 * Author: Gustavo Guidini Salerno
 * Course: CPAN226 - Lab 4
 * Date:   13-03-2026
 *
 * Description: A concurrent server that uses pthreads to handle
 * multiple client connections simultaneously, eliminating the
 * sequential bottleneck of the original server.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#define sleep(x) Sleep(1000 * (x))
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#endif

#define PORT 8080

// Struct to pass data to each thread
typedef struct {
    SOCKET client_socket;
    int client_id;
} client_data_t;

// Thread function — each thread runs this to handle one client
void* handle_client_thread(void* arg) {
    client_data_t* data = (client_data_t*)arg;
    SOCKET client_socket = data->client_socket;
    int client_id = data->client_id;
    free(data); // Free the heap-allocated struct

    char *message = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 13\r\nConnection: close\r\n\r\nHello Client!";

    printf("[Server] Handling client %d...\n", client_id);
    printf("[Server] Processing request for 5 seconds...\n");
    sleep(5);

    send(client_socket, message, (int)strlen(message), 0);
    printf("[Server] Response sent to client %d. Closing connection.\n", client_id);

#ifdef _WIN32
    closesocket(client_socket);
#else
    close(client_socket);
#endif

    return NULL;
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    SOCKET server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int addr_len = sizeof(client_addr);
    int client_count = 0;

    server_socket = socket(AF_INET, SOCK_STREAM, 0);

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(server_socket, 5);

    printf("Server listening on port %d...\n", PORT);
    printf("NOTE: This server is MULTITHREADED. It handles clients concurrently!\n\n");

    while (1) {
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &addr_len);
        if (client_socket != INVALID_SOCKET) {
            client_count++;

            client_data_t* data = (client_data_t*)malloc(sizeof(client_data_t));
            data->client_socket = client_socket;
            data->client_id = client_count;
            pthread_t thread;
            pthread_create(&thread, NULL, handle_client_thread, data);
            pthread_detach(thread);
        }
    }

#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif
    return 0;
}
