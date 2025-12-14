/*
 * Автор: Сокун Михаил
 * Назначение: UNIX domain stream-socket echo client.
 *
 * Клиент подключается к серверу по адресу SOCK_PATH, затем читает
 * строки с stdin, отправляет их серверу и печатает ответ.
 * Файл: unix_echo_client.c
 */

 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <unistd.h>
 #include <errno.h>
 
 #include <sys/types.h>
 #include <sys/socket.h>
 #include <sys/un.h>
 
 #define SOCK_PATH "/tmp/unix_echo.sock"
 #define BUF_SIZE 1024
 
 int main(void) {
     int fd;
     struct sockaddr_un addr;
     char sendbuf[BUF_SIZE];
     char recvbuf[BUF_SIZE];
 
     if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) == -1) {
         perror("socket");
         return 1;
     }
 
     memset(&addr, 0, sizeof(addr));
     addr.sun_family = AF_UNIX;
     strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);
 
     if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
         perror("connect");
         close(fd);
         return 1;
     }
 
     printf("Client: connected to %s\n", SOCK_PATH);
     printf("Type lines and press Enter. Ctrl-D to quit.\n");
 
     while (fgets(sendbuf, sizeof(sendbuf), stdin) != NULL) {
         size_t len = strlen(sendbuf);
         if (len == 0) continue;
 
         if (send(fd, sendbuf, len, 0) == -1) {
             perror("send");
             break;
         }
 
         ssize_t n = recv(fd, recvbuf, sizeof(recvbuf)-1, 0);
         if (n == -1) {
             perror("recv");
             break;
         }
         if (n == 0) {
             printf("Client: server closed connection\n");
             break;
         }
         recvbuf[n] = '\0';
         printf("echo> %s", recvbuf);
     }
 
     close(fd);
     return 0;
 }
 
 