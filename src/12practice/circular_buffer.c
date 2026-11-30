#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_CAPACITY 3

static const int item_count = 10;

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
static pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;

static int buffer[BUFFER_CAPACITY];
static int read_index = 0;
static int write_index = 0;
static int count = 0;

static void* producer(void* arg) {
  (void)arg;

  for (int value = 1; value <= item_count; value++) {
    pthread_mutex_lock(&mutex);
    while (count == BUFFER_CAPACITY) {
      puts("Производитель: жду свободное место.");
      pthread_cond_wait(&not_full, &mutex);
    }

    buffer[write_index] = value;
    printf("Производитель: записал %d в ячейку %d.\n", value, write_index);
    write_index = (write_index + 1) % BUFFER_CAPACITY;
    count++;

    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
  }

  return NULL;
}

int main(void) {
  pthread_t producer_thread;
  int rc = pthread_create(&producer_thread, NULL, producer, NULL);
  if (rc != 0) {
    fprintf(stderr, "pthread_create: %s\n", strerror(rc));
    return EXIT_FAILURE;
  }

  // Главный поток выступает потребителем.
  for (int i = 0; i < item_count; i++) {
    pthread_mutex_lock(&mutex);
    while (count == 0) {
      puts("Потребитель: жду данные.");
      pthread_cond_wait(&not_empty, &mutex);
    }

    int value = buffer[read_index];
    printf("Потребитель: забрал %d из ячейки %d.\n", value, read_index);
    read_index = (read_index + 1) % BUFFER_CAPACITY;
    count--;

    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);
  }

  pthread_join(producer_thread, NULL);
  pthread_cond_destroy(&not_empty);
  pthread_cond_destroy(&not_full);
  pthread_mutex_destroy(&mutex);
  return EXIT_SUCCESS;
}
