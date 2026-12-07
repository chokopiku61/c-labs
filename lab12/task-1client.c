// Открываем объявление Linux-команды F_SETPIPE_SZ.
#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <message size in bytes>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *end;
    errno = 0;
    long count = strtol(argv[1], &end, 10);
    // F_SETPIPE_SZ принимает размер типа int. Проверяем также, что разобрали весь аргумент.
    if (errno == ERANGE || end == argv[1] || *end != '\0' ||
        count < 1 || count > INT_MAX) {
        fprintf(stderr, "N must be an integer from 1 to %d\n", INT_MAX);
        return EXIT_FAILURE;
    }
    int n = (int)count;

    // Метку создаёт сервер. Открытие дождётся, пока FIFO откроют на чтение.
    int fd = open("fifo1", O_WRONLY);
    if (fd == -1) {
        perror("open fifo1");
        return EXIT_FAILURE;
    }

    // Linux возвращает установленную ёмкость в байтах и может округлить запрос вверх.
    int capacity = fcntl(fd, F_SETPIPE_SZ, n);
    if (capacity == -1) {
        perror("fcntl F_SETPIPE_SZ");
        close(fd);
        return EXIT_FAILURE;
    }
    if (capacity != n) {
        fprintf(stderr, "FIFO capacity is %d bytes, requested %d\n", capacity, n);
        close(fd);
        return EXIT_FAILURE;
    }

    char *message = malloc((size_t)n);
    if (message == NULL) {
        perror("malloc");
        close(fd);
        return EXIT_FAILURE;
    }

    // Берём по одной букве из алфавита на каждый байт сообщения.
    const char alphabet[] = "abcdefghijklmnopqrstuvwxyz";
    srand((unsigned int)time(NULL));
    for (int i = 0; i < n; i++) {
        message[i] = alphabet[rand() % 26];
    }

    // Передаём ровно N байт текста. Сервер определит конец по закрытию канала.
    ssize_t written = write(fd, message, (size_t)n);
    int status = EXIT_SUCCESS;
    if (written == -1) {
        perror("write fifo1");
        status = EXIT_FAILURE;
    } else if (written != n) {
        fprintf(stderr, "Incomplete message: wrote %zd of %d bytes\n", written, n);
        status = EXIT_FAILURE;
    }

    free(message);
    // После закрытия последнего конца на запись сервер сможет получить EOF.
    if (close(fd) == -1) {
        perror("close fifo1");
        status = EXIT_FAILURE;
    }
    return status;
}
