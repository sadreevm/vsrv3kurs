#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CONSUMER_COUNT = 3 };

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t all_waiting = PTHREAD_COND_INITIALIZER;
static pthread_cond_t data_ready = PTHREAD_COND_INITIALIZER;
static int waiting_count = 0;
static int ready = 0;

static void* consumer(void* arg) {
  int id = *(int*)arg;

  pthread_mutex_lock(&mutex);
  printf("Потребитель %d: жду данные.\n", id);
  waiting_count++;
  pthread_cond_signal(&all_waiting);

  while (!ready) {
    pthread_cond_wait(&data_ready, &mutex);
  }

  printf("Потребитель %d: данные готовы.\n", id);
  pthread_mutex_unlock(&mutex);
  return NULL;
}

int main(void) {
  pthread_t threads[CONSUMER_COUNT];
  int ids[CONSUMER_COUNT];
  int created = 0;

  for (; created < CONSUMER_COUNT; created++) {
    ids[created] = created + 1;
    int rc = pthread_create(&threads[created], NULL, consumer, &ids[created]);
    if (rc != 0) {
      fprintf(stderr, "pthread_create: %s\n", strerror(rc));
      break;
    }
  }

  pthread_mutex_lock(&mutex);
  while (waiting_count < created) {
    pthread_cond_wait(&all_waiting, &mutex);
  }
  ready = 1;
  puts("Главный поток: данные готовы, бужу всех.");
  pthread_cond_broadcast(&data_ready);
  pthread_mutex_unlock(&mutex);

  for (int i = 0; i < created; i++) {
    pthread_join(threads[i], NULL);
  }
  pthread_cond_destroy(&data_ready);
  pthread_cond_destroy(&all_waiting);
  pthread_mutex_destroy(&mutex);

  return 0;
}
