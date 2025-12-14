/*
 * Файл: inet_echo_client.c
 * Автор: Сокун Михаил
 */

 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <unistd.h>
 #include <errno.h>
 
 #include <sys/types.h>
 #include <sys/socket.h>
 #include <netinet/in.h>
 #include <arpa/inet.h>
 
 #define DEFAULT_PORT 12345
 #define BUF_SIZE 1024
 
 int main(int argc, char **argv) {
     if (argc < 2) {
         fprintf(stderr, "Usage: %s <server_ip> [port]\n", argv[0]);
         return 1;
     }
 
     const char *server_ip = argv[1];
     int port = (argc >= 3) ? atoi(argv[2]) : DEFAULT_PORT;
 
     int fd = socket(AF_INET, SOCK_STREAM, 0);
     if (fd < 0) {
         perror("socket");
         return 1;
     }
 
     struct sockaddr_in srv;
     memset(&srv, 0, sizeof(srv));
     srv.sin_family = AF_INET;
     srv.sin_port = htons(port);
     if (inet_aton(server_ip, &srv.sin_addr) == 0) {
         fprintf(stderr, "Invalid IP address: %s\n", server_ip);
         close(fd);
         return 1;
     }
 
     if (connect(fd, (struct sockaddr *)&srv, sizeof(srv)) < 0) {
         perror("connect");
         close(fd);
         return 1;
     }
 
     printf("Client: connected to %s:%d\n", server_ip, port);
     printf("Type lines and press Enter. Ctrl-D to quit.\n");
 
     char sendbuf[BUF_SIZE];
     char recvbuf[BUF_SIZE];
     while (fgets(sendbuf, sizeof(sendbuf), stdin) != NULL) {
         size_t len = strlen(sendbuf);
         if (len == 0) continue;
 
         /* send whole buffer */
         size_t sent = 0;
         while (sent < len) {
             ssize_t s = send(fd, sendbuf + sent, len - sent, 0);
             if (s < 0) { perror("send"); goto out; }
             sent += s;
         }
 
         /* receive echo (may arrive in parts) */
         ssize_t n = recv(fd, recvbuf, sizeof(recvbuf) - 1, 0);
         if (n < 0) { perror("recv"); goto out; }
         if (n == 0) { printf("Client: server closed connection\n"); break; }
         recvbuf[n] = '\0';
         printf("echo> %s", recvbuf);
     }
 
 out:
     close(fd);
     return 0;
 }
 
 