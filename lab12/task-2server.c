// Открываем объявление nanosleep из POSIX.
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

int main(void) {
    // Создаём обе метки до первого open, который может остановиться в ожидании клиента.
    if (mkfifo("fifo1", 0600) == -1) {
        perror("mkfifo fifo1");
        return EXIT_FAILURE;
    }
    if (mkfifo("fifo2", 0600) == -1) {
        perror("mkfifo fifo2");
        // Удаляем только метку, которую успели создать в этом запуске.
        unlink("fifo1");
        return EXIT_FAILURE;
    }

    // Клиент пишет в fifo1 и читает из fifo2. Порядок открытия одинаков у обоих.
    int from_client = open("fifo1", O_RDONLY);
    if (from_client == -1) {
        perror("open fifo1");
        return EXIT_FAILURE;
    }
    int to_client = open("fifo2", O_WRONLY);
    if (to_client == -1) {
        perror("open fifo2");
        close(from_client);
        return EXIT_FAILURE;
    }

    const struct timespec delay = {0, 100000000}; // 100 мс
    int status = EXIT_SUCCESS;
    for (;;) {
        unsigned long long number;
        // Читаем ровно столько байт, сколько клиент выделил на число того же типа.
        ssize_t count = read(from_client, &number, sizeof(number));
        if (count == 0) {
            // Клиент закрыл свой конец на запись и в канале больше нет данных.
            break;
        }
        if (count != (ssize_t)sizeof(number)) {
            if (count == -1) {
                perror("read fifo1");
            } else {
                fprintf(stderr, "Incomplete number received from fifo1\n");
            }
            status = EXIT_FAILURE;
            break;
        }

        // Печатаем полученное число. В ответ отправим уже увеличенное.
        if (printf("%llu\n", number) < 0 || fflush(stdout) == EOF) {
            perror("stdout");
            status = EXIT_FAILURE;
            break;
        }
        nanosleep(&delay, NULL);
        number++;

        ssize_t written = write(to_client, &number, sizeof(number));
        if (written != (ssize_t)sizeof(number)) {
            if (written == -1) {
                perror("write fifo2");
            } else {
                fprintf(stderr, "Incomplete number written to fifo2\n");
            }
            status = EXIT_FAILURE;
            break;
        }
    }

    // После kill -9 ядро само закроет дескрипторы. Метки удаляются перед новым запуском.
    close(to_client);
    close(from_client);
    return status;
}
