#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

// enum { ROWS = 10, COLUMNS = 5, MAX_THREADS = 6 };

// static const double matrix[ROWS][COLUMNS] = {
//     {  1.5,  3.25, -2.0,  0.0,  2.75 },
//     { -8.0, -3.50, -6.0, -9.0, -4.25 },
//     {  5.5,  0.00,  5.5,  3.0, -1.00 },
//     {  7.0,  1.50,  0.0, -2.0,  6.00 },
//     { -1.5, -2.00, -3.0, -4.0,  0.00 },
//     {  0.5,  2.00,  9.5,  3.0,  4.00 },
//     {  4.0,  4.00,  4.0,  4.0,  4.00 },
//     { -5.0, -2.50, -7.0, -2.5, -3.00 },
//     {  0.0,  3.50, -1.0,  4.0,  6.25 },
//     { -6.0, -8.00, -5.0, -4.0, -1.75 }
// };

enum { ROWS = 5, COLUMNS = 4, MAX_THREADS = 6 };

static const double matrix[ROWS][COLUMNS] = {
    {  1.5,  3.25, -2.0,  0.0 },
    { -8.0, -3.50, -6.0, -9.0 },
    {  5.5,  0.00,  5.5,  3.0 },
    {  7.0,  1.50,  0.0, -2.0 },
    { -1.5, -2.00, -3.0, -4.0 }
};

static double row_maxima[ROWS];
static pthread_mutex_t result_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    int start;
    int end;
    int error;
} RowRange;

static void *find_row_maxima(void *arg) {
    RowRange *range = arg;

    for (int row = range->start; row < range->end; row++) {
        // Начинаем с первого элемента, чтобы правильно обработать отрицательные числа.
        double maximum = matrix[row][0];
        for (int column = 1; column < COLUMNS; column++) {
            if (matrix[row][column] > maximum) {
                maximum = matrix[row][column];
            }
        }

        // Матрица доступна только для чтения. Под мьютексом записываем результат.
        range->error = pthread_mutex_lock(&result_mutex);
        if (range->error != 0) {
            fprintf(stderr, "pthread_mutex_lock: %d\n", range->error);
            return NULL;
        }
        row_maxima[row] = maximum;
        range->error = pthread_mutex_unlock(&result_mutex);
        if (range->error != 0) {
            fprintf(stderr, "pthread_mutex_unlock: %d\n", range->error);
            return NULL;
        }
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    int thread_count = 4;
    if (argc != 1) {
        if (argc != 2 || argv[1][0] < '4' || argv[1][0] > '6' || argv[1][1] != '\0') {
            fprintf(stderr, "Usage: %s [4|5|6]\n", argv[0]);
            return EXIT_FAILURE;
        }
        thread_count = argv[1][0] - '0';
    }

    pthread_t threads[MAX_THREADS];
    RowRange ranges[MAX_THREADS];
    int rows_per_thread = ROWS / thread_count;
    int started = 0;
    int status = EXIT_SUCCESS;

    for (int i = 0; i < thread_count; i++) {
        ranges[i] = (RowRange){i * rows_per_thread, (i + 1) * rows_per_thread, 0};
        int error = pthread_create(&threads[i], NULL, find_row_maxima, &ranges[i]);
        if (error != 0) {
            fprintf(stderr, "pthread_create: %d\n", error);
            status = EXIT_FAILURE;
            break;
        }
        started++;
    }

    // Основной поток берёт хвост, пока рабочие потоки обрабатывают свои строки.
    RowRange remainder = {thread_count * rows_per_thread, ROWS, 0};
    if (started == thread_count && remainder.start < remainder.end) {
        find_row_maxima(&remainder);
        if (remainder.error != 0) {
            status = EXIT_FAILURE;
        }
    }

    for (int i = 0; i < started; i++) {
        int error = pthread_join(threads[i], NULL);
        if (error != 0) {
            fprintf(stderr, "pthread_join: %d\n", error);
            return EXIT_FAILURE;
        }
        if (ranges[i].error != 0) {
            status = EXIT_FAILURE;
        }
    }

    int error = pthread_mutex_destroy(&result_mutex);
    if (error != 0) {
        fprintf(stderr, "pthread_mutex_destroy: %d\n", error);
        return EXIT_FAILURE;
    }
    if (status != EXIT_SUCCESS) {
        return status;
    }

    for (int row = 0; row < ROWS; row++) {
        printf("Row %d: max = %g\n", row + 1, row_maxima[row]);
    }

    return EXIT_SUCCESS;
}
