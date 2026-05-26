#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUF_SIZE 1024

int main() {
    int sock;
    struct sockaddr_in server_addr, client_addr;
    char buffer[BUF_SIZE];
    socklen_t client_len = sizeof(client_addr);

    // udp socket creation
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("error creation of socket");
        return -1;
    }
    // setting server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; //any interface
    server_addr.sin_port = htons(PORT);

    //socket binding to port
    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("error bind");
        close(sock);
        return -1;
    }

    // NONBLOCKING SOCKET
    int flags = fcntl(sock, F_GETFL, 0);
    if (fcntl(sock, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("error fcntl (setting O_NONBLOCK)");
        close(sock);
        return -1;
    }

    printf("[Info] server listening on port %d .\n", PORT);
    printf("To test server: echo 'Hello from client' | nc -u 127.0.0.1 %d\n\n", PORT);

    while (1) {
        
        // attempt to read from socket
        ssize_t recv_len = recvfrom(sock, buffer, BUF_SIZE - 1, 0, 
                                    (struct sockaddr *)&client_addr, &client_len);

        if (recv_len < 0) {

            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                usleep(500);
            } else {
                perror("\n[error] recvfrom");
                break;
            }
        } else {
            // we got the data incoming
            buffer[recv_len] = '\0';
            printf("\n\n>>> got the data: %s", buffer);
            printf(">>> from: %s:%d\n\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        }
    }

    close(sock);
    return 0;
}