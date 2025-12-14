/*
 * Автор: Сокун Михаил
 * Назначение: UNIX domain stream-socket echo server.
 *
 * Сервер создаёт сокет в домене AF_UNIX по пути SOCK_PATH,
 * слушает подключения (listen/accept). Для каждого клиента
 * в этом простом варианте сервер обслуживает клиента последовательно
 * (один за другим) — читает данные и отправляет их обратно.
 * Файл: unix_echo_server.c
 */

 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <unistd.h>
 #include <errno.h>
 #include <signal.h>
 
 #include <sys/types.h>
 #include <sys/socket.h>
 #include <sys/un.h>
 
 #define SOCK_PATH "/tmp/unix_echo.sock"
 #define BACKLOG 5
 #define BUF_SIZE 1024
 
 static int server_fd = -1;
 
 /* Убираем сокет-файл при завершении */
 static void cleanup_and_exit(int sig) {
     if (server_fd != -1) close(server_fd);
     unlink(SOCK_PATH);
     printf("\nServer: exiting (signal %d). Socket removed: %s\n", sig, SOCK_PATH);
     exit(0);
 }
 
 int main(void) {
     struct sockaddr_un addr;
     char buf[BUF_SIZE];
 
     /* Обработчики сигналов для аккуратного завершения */
     struct sigaction sa;
     sa.sa_handler = cleanup_and_exit;
     sigemptyset(&sa.sa_mask);
     sa.sa_flags = 0;
     sigaction(SIGINT, &sa, NULL);
     sigaction(SIGTERM, &sa, NULL);
 
     if ((server_fd = socket(AF_UNIX, SOCK_STREAM, 0)) == -1) {
         perror("socket");
         return 1;
     }
 
     memset(&addr, 0, sizeof(addr));
     addr.sun_family = AF_UNIX;
     strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);
 
     /* Удаляем предыдущий файл-сокет, если есть */
     unlink(SOCK_PATH);
 
     if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
         perror("bind");
         close(server_fd);
         return 1;
     }
 
     if (listen(server_fd, BACKLOG) == -1) {
         perror("listen");
         close(server_fd);
         unlink(SOCK_PATH);
         return 1;
     }
 
     printf("Server: listening on %s\n", SOCK_PATH);
 
     for (;;) {
         int client_fd;
         ssize_t n;
         struct sockaddr_un client_addr;
         socklen_t client_len = sizeof(client_addr);
 
         client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
         if (client_fd == -1) {
             if (errno == EINTR) continue;
             perror("accept");
             break;
         }
 
         printf("Server: client connected\n");
 
         /* Простой loop: читаем, печатаем на сервере и эхом отсылаем клиенту */
         while ((n = recv(client_fd, buf, sizeof(buf), 0)) > 0) {
             /* Печать на сервере (без гарантии строковой законченности) */
             printf("Server received (%zd bytes): ", n);
             fwrite(buf, 1, n, stdout);
             printf("\n");
 
             /* Эхо-ответ */
             if (send(client_fd, buf, n, 0) == -1) {
                 perror("send");
                 break;
             }
         }
 
         if (n == 0) {
             printf("Server: client closed connection\n");
         } else if (n < 0) {
             perror("recv");
         }
 
         close(client_fd);
     }
 
     /* Очистка */
     close(server_fd);
     unlink(SOCK_PATH);
     return 0;
 }
 
 