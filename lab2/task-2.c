// Открываем объявление nanosleep из POSIX.
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    int expected;  // Сколько процессов нужно для запуска.
    int joined;    // Сколько номеров уже выдано.
    int turn;      // У кого ход. 0 означает, что число ещё не отправили.
    int number;    // Число, которое передаётся по кругу.
} SharedData;

static int run_ring(SharedData *shared, int shmid, int fd, int id, int n) {
    const struct timespec delay = {0, 10000000}; // 10 мс

    for (;;) {
        if (flock(fd, LOCK_EX) == -1) {
            perror("flock: lock");
            return EXIT_FAILURE;
        }

        if (id == 1 && shared->joined == n && shared->turn == 0) {
            srand((unsigned int)time(NULL));
            shared->number = rand() % 100;
            shared->turn = n == 1 ? 1 : 2;
        }

        if (shared->turn == id) {
            shared->number++;
            if (id == 1) {
                printf("%d\n", shared->number);
                if (shmctl(shmid, IPC_RMID, NULL) == -1) {
                    perror("shmctl");
                    return EXIT_FAILURE;
                }
            } else {
                shared->turn = id == n ? 1 : id + 1;
            }
            // main вызовет close(fd), который освободит блокировку.
            return EXIT_SUCCESS;
        }

        // Отпускаем блокировку, чтобы другие могли зарегистрироваться или сделать ход.
        if (flock(fd, LOCK_UN) == -1) {
            perror("flock: unlock");
            return EXIT_FAILURE;
        }
        nanosleep(&delay, NULL);
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <number of processes>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *end;
    errno = 0;
    long count = strtol(argv[1], &end, 10);
    // Итоговое число может достигать N + 99.
    if (errno == ERANGE || end == argv[1] || *end != '\0' ||
        count < 1 || count > INT_MAX - 99) {
        fprintf(stderr, "N must be an integer from 1 to %d\n", INT_MAX - 99);
        return EXIT_FAILURE;
    }
    int n = (int)count;

    const char *path = "task-2.c";
    key_t key = ftok(path, 'L');
    if (key == (key_t)-1) {
        perror("ftok");
        return EXIT_FAILURE;
    }

    // Все экземпляры блокируют один и тот же файл при работе с сегментом.
    int fd = open(path, O_RDONLY);
    if (fd == -1) {
        perror("open");
        return EXIT_FAILURE;
    }
    if (flock(fd, LOCK_EX) == -1) {
        perror("flock: lock");
        close(fd);
        return EXIT_FAILURE;
    }

    int shmid = shmget(key, sizeof(SharedData), IPC_CREAT | 0600);
    if (shmid == -1) {
        perror("shmget");
        close(fd);
        return EXIT_FAILURE;
    }
    SharedData *shared = shmat(shmid, NULL, 0);
    if (shared == (void *)-1) {
        perror("shmat");
        close(fd);
        return EXIT_FAILURE;
    }

    // В новом сегменте все поля равны нулю. Здесь блокировка уже взята.
    if (shared->joined == 0) {
        shared->expected = n;
    }

    int id = 0;
    if (shared->expected != n) {
        fprintf(stderr, "This run expects N=%d\n", shared->expected);
    } else if (shared->joined == n) {
        fprintf(stderr, "All %d process numbers are taken\n", n);
    } else {
        id = ++shared->joined;
    }

    int status = EXIT_FAILURE;
    if (flock(fd, LOCK_UN) == -1) {
        perror("flock: unlock");
    } else if (id != 0) {
        status = run_ring(shared, shmid, fd, id, n);
    }

    if (close(fd) == -1) {
        perror("close");
        status = EXIT_FAILURE;
    }
    if (shmdt(shared) == -1) {
        perror("shmdt");
        status = EXIT_FAILURE;
    }
    return status;
}
