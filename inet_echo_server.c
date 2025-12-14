/*
 * Файл: inet_echo_server.c
 * Автор: Сокун Михаил
 */

 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <unistd.h>
 #include <errno.h>
 #include <signal.h>
 
 #include <sys/types.h>
 #include <sys/socket.h>
 #include <netinet/in.h>
 #include <arpa/inet.h>
 
 #define DEFAULT_PORT 12345
 #define BACKLOG 10
 #define BUF_SIZE 1024
 
 /* Дескриптор серверного сокета */
 static int listen_fd = -1;
 
 /* Обработчик SIGCHLD */
 static void sigchld_handler(int sig) {
     (void)sig;
     while (waitpid(-1, NULL, WNOHANG) > 0) { }
 }
 
 /* Обработчик сигналов SIGINT и SIGTERM */
 static void shutdown_handler(int sig) {
     (void)sig;
     if (listen_fd != -1)
         close(listen_fd);
     printf("\nServer: shutting down\n");
     exit(0);
 }
 
 int main(int argc, char **argv) {
     /* Номер порта берётся из аргументов командной строки
        или используется порт по умолчанию */
     int port = (argc >= 2) ? atoi(argv[1]) : DEFAULT_PORT;
     struct sockaddr_in srv_addr;
 
     /* Установка обработчика SIGCHLD */
     struct sigaction sa;
     sa.sa_handler = sigchld_handler;
     sigemptyset(&sa.sa_mask);
     sa.sa_flags = SA_RESTART;
     sigaction(SIGCHLD, &sa, NULL);
 
     /* Установка обработчиков сигналов завершения */
     signal(SIGINT, shutdown_handler);
     signal(SIGTERM, shutdown_handler);
 
     /* Создание TCP-сокета в домене Internet */
     if ((listen_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
         perror("socket");
         return 1;
     }
 
     /* Разрешаем повторное использование адреса */
     int opt = 1;
     if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
         perror("setsockopt");
         close(listen_fd);
         return 1;
     }
 
     /* Инициализация структуры адреса сервера */
     memset(&srv_addr, 0, sizeof(srv_addr));
     srv_addr.sin_family = AF_INET;
     srv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
     srv_addr.sin_port = htons(port);
 
     /* Привязка сокета к адресу и порту */
     if (bind(listen_fd, (struct sockaddr *)&srv_addr, sizeof(srv_addr)) < 0) {
         perror("bind");
         close(listen_fd);
         return 1;
     }
 
     /* Перевод сокета в режим прослушивания */
     if (listen(listen_fd, BACKLOG) < 0) {
         perror("listen");
         close(listen_fd);
         return 1;
     }
 
     printf("Server: listening on 0.0.0.0:%d\n", port);
 
     /* Основной цикл ожидания клиентских подключений */
     for (;;) {
         int client_fd;
         struct sockaddr_in cli_addr;
         socklen_t cli_len = sizeof(cli_addr);
 
         /* Принятие входящего соединения */
         client_fd = accept(listen_fd, (struct sockaddr *)&cli_addr, &cli_len);
         if (client_fd < 0) {
             if (errno == EINTR) continue;
             perror("accept");
             break;
         }
 
         printf("Server: connection from %s:%d\n",
                inet_ntoa(cli_addr.sin_addr), ntohs(cli_addr.sin_port));
 
         /* Создание дочернего процесса для обслуживания клиента */
         pid_t pid = fork();
         if (pid < 0) {
             perror("fork");
             close(client_fd);
             continue;
         }
 
         if (pid == 0) {
             /* Дочерний процесс */
             close(listen_fd);
             char buf[BUF_SIZE];
             ssize_t n;
 
             /* Приём данных от клиента и отправка эхо-ответа */
             while ((n = recv(client_fd, buf, sizeof(buf), 0)) > 0) {
                 ssize_t sent = 0;
                 while (sent < n) {
                     ssize_t s = send(client_fd, buf + sent, n - sent, 0);
                     if (s < 0) {
                         perror("send");
                         close(client_fd);
                         exit(1);
                     }
                     sent += s;
                 }
             }
 
             if (n == 0) {
                 /* Клиент закрыл соединение */
                 printf("Server (child %d): client closed\n", getpid());
             } else {
                 perror("recv");
             }
 
             close(client_fd);
             exit(0);
         } else {
             /* Родительский процесс закрывает сокет клиента */
             close(client_fd);
         }
     }
 
     close(listen_fd);
     return 0;
 }
 
 