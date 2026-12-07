// Открываем объявление nanosleep из POSIX.
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

int main(void) {
    // Сервер тоже сперва открывает fifo1, но со стороны чтения.
    int to_server = open("fifo1", O_WRONLY);
    if (to_server == -1) {
        perror("open fifo1");
        return EXIT_FAILURE;
    }
    int from_server = open("fifo2", O_RDONLY);
    if (from_server == -1) {
        perror("open fifo2");
        close(to_server);
        return EXIT_FAILURE;
    }

    const struct timespec delay = {0, 100000000}; // 100 мс
    // Эта единица запускает обмен. Дальше отправляем полученное число плюс один.
    unsigned long long number = 1;
    int status = EXIT_SUCCESS;
    for (;;) {
        // Записываем байты числа, поэтому передаём его адрес и размер.
        ssize_t written = write(to_server, &number, sizeof(number));
        if (written != (ssize_t)sizeof(number)) {
            if (written == -1) {
                perror("write fifo1");
            } else {
                fprintf(stderr, "Incomplete number written to fifo1\n");
            }
            status = EXIT_FAILURE;
            break;
        }

        ssize_t count = read(from_server, &number, sizeof(number));
        if (count == 0) {
            // Сервер закрыл свой конец на запись и в канале больше нет данных.
            break;
        }
        if (count != (ssize_t)sizeof(number)) {
            if (count == -1) {
                perror("read fifo2");
            } else {
                fprintf(stderr, "Incomplete number received from fifo2\n");
            }
            status = EXIT_FAILURE;
            break;
        }

        // Сразу показываем число даже при выводе в файл. SIGKILL не сбрасывает буфер stdout.
        if (printf("%llu\n", number) < 0 || fflush(stdout) == EOF) {
            perror("stdout");
            status = EXIT_FAILURE;
            break;
        }
        nanosleep(&delay, NULL);
        number++;
    }

    close(from_server);
    close(to_server);
    return status;
}
