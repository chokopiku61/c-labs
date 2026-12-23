#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define ROWS 10
#define COLUMNS 4

const double matrix[ROWS][COLUMNS] = {
    {  1.5,  3.25, -2.0,  0.0 },
    { -8.0, -3.50, -6.0, -9.0 },
    {  5.5,  0.00,  5.5,  3.0 },
    {  7.0,  1.50,  0.0, -2.0 },
    { -1.5, -2.00, -3.0, -4.0 },
    {  0.5,  2.00,  9.5,  3.0 },
    {  4.0,  4.00,  4.0,  4.0 },
    { -5.0, -2.50, -7.0, -2.5 },
    {  0.0,  3.50, -1.0,  6.25 },
    { -6.0, -8.00, -5.0, -1.75 }
};

double row_maxima[ROWS];
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    int start;
    int end;
} RowRange;

void *find_row_maxima(void *arg) {
    RowRange *range = arg;

    for (int i = range->start; i < range->end; i++) {
        double max = matrix[i][0];
        for (int j = 1; j < COLUMNS; j++) {
            if (matrix[i][j] > max) {
                max = matrix[i][j];
            }
        }

        pthread_mutex_lock(&mutex);
        row_maxima[i] = max;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    int n = 4;
    if (argc > 1) {
        if (argc != 2 || argv[1][0] < '4' || argv[1][0] > '6' || argv[1][1] != '\0') {
            fprintf(stderr, "Usage: %s [4|5|6]\n", argv[0]);
            return EXIT_FAILURE;
        }
        n = argv[1][0] - '0';
    }

    pthread_t threads[6];
    RowRange ranges[6];
    int rows = ROWS / n;

    for (int i = 0; i < n; i++) {
        ranges[i].start = i * rows;
        ranges[i].end = (i + 1) * rows;
        if (pthread_create(&threads[i], NULL, find_row_maxima, &ranges[i]) != 0) {
            fprintf(stderr, "Failed to create thread %d\n", i);
            exit(EXIT_FAILURE);
        }
    }

    // Оставшиеся строки обрабатывает основной поток.
    RowRange remainder = {n * rows, ROWS};
    find_row_maxima(&remainder);

    for (int i = 0; i < n; i++) {
        if (pthread_join(threads[i], NULL) != 0) {
            fprintf(stderr, "Failed to join thread %d\n", i);
            exit(EXIT_FAILURE);
        }
    }
    pthread_mutex_destroy(&mutex);

    for (int i = 0; i < ROWS; i++) {
        printf("Row %d: max = %g\n", i + 1, row_maxima[i]);
    }
    return EXIT_SUCCESS;
}
