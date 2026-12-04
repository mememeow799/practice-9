
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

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

int main(int argc, char *argv[])
{
    if (argc < 2 || argc > 3)
    {
        printf("Использование: %s <IP-адрес> [порт]\n", argv[0]);
        return 1;
    }

    int port = 5000;

    if (argc == 3)
    {
        char *end;
        long value = strtol(argv[2], &end, 10);

        if (*argv[2] == '\0' || *end != '\0' ||
            value < 1 || value > 65535)
        {
            printf("Ошибка: некорректный номер порта.\n");
            return 1;
        }

        port = (int)value;
    }

    int client_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (client_sock < 0)
    {
        perror("Ошибка создания сокета");
        return 1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((unsigned short)port);

    if (inet_pton(AF_INET, argv[1],
                  &server_addr.sin_addr) != 1)
    {
        printf("Ошибка: некорректный IP-адрес.\n");
        close(client_sock);
        return 1;
    }

    if (connect(client_sock, (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0)
    {
        perror("Ошибка подключения к серверу");
        close(client_sock);
        return 1;
    }

    printf("Подключение к серверу установлено.\n");

    char buffer[BUFFER_SIZE];
    char message[BUFFER_SIZE];

    int result = recv_line(client_sock, buffer, sizeof(buffer));

    if (result <= 0)
    {
        printf("Сервер завершил соединение.\n");
        close(client_sock);
        return 1;
    }

    printf("Сервер: %s\n", buffer);

    while (1)
    {
        printf("Введите число: ");
        fflush(stdout);

        if (fgets(buffer, sizeof(buffer), stdin) == NULL)
            break;

        buffer[strcspn(buffer, "\n")] = '\0';

        if (snprintf(message, sizeof(message),
                     "%s\n", buffer) >= (int)sizeof(message))
        {
            printf("Слишком длинный ввод.\n");
            continue;
        }

        if (send_all(client_sock, message) < 0)
        {
            printf("Ошибка отправки данных.\n");
            break;
        }

        result = recv_line(client_sock, buffer, sizeof(buffer));

        if (result <= 0)
        {
            printf("Соединение с сервером завершено.\n");
            break;
        }

        printf("Сервер: %s\n", buffer);

        if (strcmp(buffer, "Поздравляем! Вы угадали число!") == 0)
            break;
    }

    close(client_sock);

    printf("Соединение закрыто.\n");

    return 0;
}

