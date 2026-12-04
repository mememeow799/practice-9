
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define BUFFER_SIZE 256

// Отправка всех данных через сокет
int send_all(int sock, const char *data)
{
    size_t total = 0;
    size_t len = strlen(data);

    while (total < len)
    {
        ssize_t n = send(sock, data + total, len - total, 0);

        if (n <= 0)
            return -1;

        total += n;
    }

    return 0;
}

// Получение одной строки
int recv_line(int sock, char *buffer, size_t size)
{
    size_t i = 0;
    char c;

    while (i < size - 1)
    {
        ssize_t n = recv(sock, &c, 1, 0);

        if (n == 0)
            return 0;

        if (n < 0)
            return -1;

        if (c == '\n')
            break;

        buffer[i++] = c;
    }

    buffer[i] = '\0';
    return 1;
}

// Вывод сообщений сервера с адресом клиента
void log_message(const char *ip, const char *message)
{
    printf("%s: %s\n", ip, message);
    fflush(stdout);
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Использование: %s <порт>\n", argv[0]);
        return 1;
    }

    char *end;
    long port = strtol(argv[1], &end, 10);

    if (*argv[1] == '\0' || *end != '\0' || port < 1 || port > 65535)
    {
        printf("Ошибка: некорректный номер порта.\n");
        return 1;
    }

    signal(SIGPIPE, SIG_IGN);
    srand((unsigned int)time(NULL));

    int server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0)
    {
        perror("Ошибка создания сокета");
        return 1;
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons((unsigned short)port);

    if (bind(server_sock, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Ошибка bind");
        close(server_sock);
        return 1;
    }

    if (listen(server_sock, 5) < 0)
    {
        perror("Ошибка listen");
        close(server_sock);
        return 1;
    }

    printf("Сервер запущен на порту %ld.\n", port);
    printf("Ожидание подключений...\n");

    while (1)
    {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);

        int client_sock = accept(server_sock,
                                 (struct sockaddr *)&client_addr,
                                 &client_len);

        if (client_sock < 0)
        {
            if (errno == EINTR)
                continue;

            perror("Ошибка accept");
            continue;
        }

        char ip[INET_ADDRSTRLEN];

        if (inet_ntop(AF_INET, &client_addr.sin_addr,
                      ip, sizeof(ip)) == NULL)
        {
            strcpy(ip, "unknown");
        }

        log_message(ip, "Клиент подключился");

        int number = rand() % 100 + 1;
        char buffer[BUFFER_SIZE];
        char response[BUFFER_SIZE];

        snprintf(response, sizeof(response),
                 "Я загадал число от 1 до 100. Введите попытку.");

        send_all(client_sock, response);
        send_all(client_sock, "\n");

        while (1)
        {
            int result = recv_line(client_sock, buffer, sizeof(buffer));

            if (result <= 0)
                break;

            char attempt_log[BUFFER_SIZE + 32];
            snprintf(attempt_log, sizeof(attempt_log),
                     "Попытка: %s", buffer);

            log_message(ip, attempt_log);

            char *endptr;
            errno = 0;
            long guess = strtol(buffer, &endptr, 10);

            while (*endptr == ' ' || *endptr == '\t')
                endptr++;

            if (errno == ERANGE || endptr == buffer ||
                *endptr != '\0' || guess < 1 || guess > 100)
            {
                strcpy(response,
                       "Введите целое число от 1 до 100.");
            }
            else if (guess < number)
            {
                strcpy(response, "Загаданное число больше.");
            }
            else if (guess > number)
            {
                strcpy(response, "Загаданное число меньше.");
            }
            else
            {
                strcpy(response,
                       "Поздравляем! Вы угадали число!");

                log_message(ip, response);

                send_all(client_sock, response);
                send_all(client_sock, "\n");

                break;
            }

            log_message(ip, response);

            if (send_all(client_sock, response) < 0 ||
                send_all(client_sock, "\n") < 0)
                break;
        }

        log_message(ip, "Клиент отключился");

        close(client_sock);
    }

    close(server_sock);
    return 0;
}

