// Открываем объявления POSIX в заголовках при сборке со строгим стандартом C.
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    // Создаём файловую метку FIFO. Права 0600 дают владельцу чтение и запись.
    if (mkfifo("fifo1", 0600) == -1) {
        perror("mkfifo fifo1");
        return EXIT_FAILURE;
    }

    // Сервер ждёт здесь, пока клиент не откроет тот же канал на запись.
    int fd = open("fifo1", O_RDONLY);
    if (fd == -1) {
        perror("open fifo1");
        unlink("fifo1");
        return EXIT_FAILURE;
    }

    // Это размер порции для чтения. Ёмкость FIFO задаёт клиент.
    char buffer[4096];
    ssize_t count;
    size_t received = 0;
    int status = EXIT_SUCCESS;
    while ((count = read(fd, buffer, sizeof(buffer))) > 0) {
        // Пишем столько байт, сколько вернул read. Для fwrite один элемент здесь равен одному байту.
        if (fwrite(buffer, 1, (size_t)count, stdout) != (size_t)count) {
            perror("fwrite");
            status = EXIT_FAILURE;
            break;
        }
        received += (size_t)count;
    }
    if (count == -1) {
        perror("read fifo1");
        status = EXIT_FAILURE;
    } else if (received == 0 && status == EXIT_SUCCESS) {
        // Так бывает, например, если клиент завершился до записи из-за ёмкости FIFO.
        fprintf(stderr, "No message received\n");
        status = EXIT_FAILURE;
    }

    // В stdout уже записаны байты сообщения. Выводим их из буфера без добавления '\n'.
    if (fflush(stdout) == EOF) {
        perror("fflush");
        status = EXIT_FAILURE;
    }
    if (close(fd) == -1) {
        perror("close fifo1");
        status = EXIT_FAILURE;
    }
    // Удаляем метку, чтобы следующий запуск снова мог вызвать mkfifo.
    if (unlink("fifo1") == -1) {
        perror("unlink fifo1");
        status = EXIT_FAILURE;
    }
    return status;
}
