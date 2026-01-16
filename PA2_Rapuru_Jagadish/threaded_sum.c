#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>

typedef struct _thread_data_t {
    const int *data;
    int startInd;
    int endInd;
    pthread_mutex_t *lock;
    long long int *totalSum;
} thread_data_t;

int readFile(const char filename[], int **data);
void *arraySum(void *arg);

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Not enough parameters. Usage: %s <filename> <num_threads>\n", argv[0]);
        return -1;
    }

    const char *filename = argv[1];
    int num_threads = atoi(argv[2]);

    if (num_threads <= 0) {
        fprintf(stderr, "Invalid number of threads. Please specify a positive integer.\n");
        return -1;
    }

    int *data = NULL;
    int num_elements = readFile(filename, &data);

    if (num_elements <= 0) {
        fprintf(stderr, "Failed to read data from file '%s'.\n", filename);
        return -1;
    }

    if (num_threads > num_elements) {
        fprintf(stderr, "Too many threads requested.\n");
        free(data);
        return -1;
    }

    long long int total_sum = 0;
    pthread_t threads[num_threads];
    thread_data_t thread_data[num_threads];
    pthread_mutex_t mutex_lock;

    if (pthread_mutex_init(&mutex_lock, NULL) != 0) {
        fprintf(stderr, "Failed to initialize mutex.\n");
        free(data);
        return -1;
    }

    struct timeval start_time, end_time;
    gettimeofday(&start_time, NULL);

    int elements_per_thread = num_elements / num_threads;
    int remaining_elements = num_elements % num_threads;
    int start_index = 0;

    for (int i = 0; i < num_threads; i++) {
        int end_index = start_index + elements_per_thread + (remaining_elements > 0 ? 1 : 0);
        
        thread_data[i].data = data;
        thread_data[i].startInd = start_index;
        thread_data[i].endInd = end_index;
        thread_data[i].lock = &mutex_lock;
        thread_data[i].totalSum = &total_sum;

        if (pthread_create(&threads[i], NULL, arraySum, &thread_data[i]) != 0) {
            fprintf(stderr, "Failed to create thread %d.\n", i);
            pthread_mutex_destroy(&mutex_lock);
            free(data);
            return -1;
        }

        start_index = end_index;
        if (remaining_elements > 0) remaining_elements--;
    }

    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    gettimeofday(&end_time, NULL);
    double execution_time = (end_time.tv_sec - start_time.tv_sec) * 1000.0 +
                            (end_time.tv_usec - start_time.tv_usec) / 1000.0;

    printf("Total sum: %lld\n", total_sum);
    printf("Execution time: %.2f ms\n", execution_time);

    pthread_mutex_destroy(&mutex_lock);
    free(data);

    pthread_exit(NULL);  
}

int readFile(const char filename[], int **data) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf("File not found...\n");
        return -1;
    }

    int num_elements = 0;
    int capacity = 10;
    *data = malloc(capacity * sizeof(int));
    if (*data == NULL) {
        printf("Memory allocation failed.\n");
        fclose(file);
        return -1;
    }

    int value;
    while (fscanf(file, "%d", &value) == 1) {
        if (num_elements == capacity) {
            capacity *= 2;
            int *temp = realloc(*data, capacity * sizeof(int));
            if (temp == NULL) {
                printf("Memory reallocation failed.\n");
                free(*data);
                fclose(file);
                return -1;
            }
            *data = temp;
        }
        (*data)[num_elements] = value;
        num_elements++;
    }

    fclose(file);
    return num_elements;
}

void *arraySum(void *arg) {
    thread_data_t *thread_data = (thread_data_t *)arg;
    const int *array = thread_data->data;
    int start = thread_data->startInd;
    int end = thread_data->endInd;
    long long int threadSum = 0;

    // Compute local sum
    for (int i = start; i < end; i++) {
        threadSum += array[i];
    }

    // Critical section: Update shared total sum
    pthread_mutex_lock(thread_data->lock);
    *(thread_data->totalSum) += threadSum;
    pthread_mutex_unlock(thread_data->lock);

    return NULL;
}