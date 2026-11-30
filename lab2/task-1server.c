#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>

int main(void) {
    // Имя файла и символ должны совпадать с аргументами ftok в клиенте.
    key_t key = ftok("task-1client.c", 'C');
    if (key == (key_t)-1) {
        perror("ftok");
        return EXIT_FAILURE;
    }

    // Ищем готовый сегмент любого размера. Создаёт его только клиент.
    int shmid = shmget(key, 0, 0);
    if (shmid == -1) {
        perror("shmget");
        return EXIT_FAILURE;
    }

    const char *text = shmat(shmid, NULL, SHM_RDONLY);
    if (text == (void *)-1) {
        perror("shmat");
        return EXIT_FAILURE;
    }

    // Клиент принимает непустую строку. Первый символ уже образует серию длины 1.
    size_t current_start = 0;
    size_t best_start = 0;
    size_t best_length = 1;

    // Работаем с элементами char. Для однобайтовых символов индекс начинается с 0.
    for (size_t i = 1; text[i] != '\0'; i++) {
        if (text[i] != text[i - 1]) {
            current_start = i;
        }

        // Включаем в длину оба края серии: от current_start до i.
        size_t current_length = i - current_start + 1;
        if (current_length > best_length) {
            // Строгое сравнение сохраняет первую серию при равных длинах.
            best_start = current_start;
            best_length = current_length;
        }
    }

    // %zu печатает size_t. Символ серии берём по индексу её начала.
    int status = EXIT_SUCCESS;
    if (printf("index=%zu length=%zu symbol=%c\n",
               best_start, best_length, text[best_start]) < 0) {
        perror("printf");
        status = EXIT_FAILURE;
    }

    if (shmdt(text) == -1) {
        perror("shmdt");
        status = EXIT_FAILURE;
    }

    // Отключение освобождает адрес у сервера, а IPC_RMID удаляет сам сегмент.
    if (shmctl(shmid, IPC_RMID, NULL) == -1) {
        perror("shmctl");
        status = EXIT_FAILURE;
    }
    return status;
}
