// Открываем объявления POSIX в заголовках при сборке со строгим стандартом C.
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    if (mkfifo("fifo1", 0600) == -1) {
        perror("mkfifo fifo1");
        return EXIT_FAILURE;
    }

    int fd = open("fifo1", O_RDONLY);
    if (fd == -1) {
        perror("open fifo1");
        unlink("fifo1");
        return EXIT_FAILURE;
    }

    char buffer[4096];
    ssize_t count;
    size_t received = 0;
    int status = EXIT_SUCCESS;
    while ((count = read(fd, buffer, sizeof(buffer))) > 0) {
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
        fprintf(stderr, "No message received\n");
        status = EXIT_FAILURE;
    }
    if (fflush(stdout) == EOF) {
        perror("fflush");
        status = EXIT_FAILURE;
    }
    if (close(fd) == -1) {
        perror("close fifo1");
        status = EXIT_FAILURE;
    }
    
    if (unlink("fifo1") == -1) {
        perror("unlink fifo1");
        status = EXIT_FAILURE;
    }
    return status;
}
