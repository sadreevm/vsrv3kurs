#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ITEM_COUNT = 5 };

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
static pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;

static int slot;
static int full = 0;

static void* producer(void* arg) {
  (void)arg;

  for (int value = 1; value <= ITEM_COUNT; value++) {
    pthread_mutex_lock(&mutex);
    while (full) {
      puts("Производитель: жду свободное место.");
      pthread_cond_wait(&not_full, &mutex);
    }

    slot = value;
    full = 1;
    printf("Производитель: положил %d.\n", value);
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
  for (int i = 0; i < ITEM_COUNT; i++) {
    pthread_mutex_lock(&mutex);
    while (!full) {
      puts("Потребитель: жду данные.");
      pthread_cond_wait(&not_empty, &mutex);
    }

    int value = slot;
    full = 0;
    printf("Потребитель: забрал %d.\n", value);
    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);
  }

  pthread_join(producer_thread, NULL);
  pthread_cond_destroy(&not_empty);
  pthread_cond_destroy(&not_full);
  pthread_mutex_destroy(&mutex);

  return 0;
}
