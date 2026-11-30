#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>

int main(int argc, char *argv[]) {
    if (argc != 2 || argv[1][0] == '\0') {
        fprintf(stderr, "Usage: %s <non-empty string>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Сервер использует тот же исходный файл и символ 'C' для получения ключа.
    key_t key = ftok("task-1client.c", 'C');
    if (key == (key_t)-1) {
        perror("ftok");
        return EXIT_FAILURE;
    }

    // Дополнительный байт нужен под '\0', по которому сервер найдёт конец строки.
    size_t size = strlen(argv[1]) + 1;

    // IPC_EXCL защищает предыдущую строку от перезаписи, пока её не прочитал сервер.
    int shmid = shmget(key, size, IPC_CREAT | IPC_EXCL | 0600);
    if (shmid == -1) {
        perror("shmget");
        return EXIT_FAILURE;
    }

    // NULL позволяет системе выбрать адрес, а 0 разрешает чтение и запись.
    char *text = shmat(shmid, NULL, 0);
    if (text == (void *)-1) {
        perror("shmat");
        // Записать строку не удалось. Удаляем созданный нами сегмент.
        if (shmctl(shmid, IPC_RMID, NULL) == -1) {
            perror("shmctl");
        }
        return EXIT_FAILURE;
    }

    // Копируем строку из аргумента, включая завершающий '\0'.
    memcpy(text, argv[1], size);

    // Отключаемся, оставляя сегмент для сервера. Сервер запускают после клиента.
    if (shmdt(text) == -1) {
        perror("shmdt");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
