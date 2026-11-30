#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static const int number_count = 10;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t state_changed = PTHREAD_COND_INITIALIZER;

static int number;
static bool has_number = false;
static bool finished = false;

static void* generate_numbers(void* arg) {
  (void)arg;

  for (int i = 0; i < number_count; i++) {
    sleep(1);
    pthread_mutex_lock(&mutex);
    while (has_number) {
      pthread_cond_wait(&state_changed, &mutex);
    }

    number = rand() % 20 + 1;
    has_number = true;
    printf("Генератор: %d\n", number);
    pthread_cond_broadcast(&state_changed);
    pthread_mutex_unlock(&mutex);
  }
  return NULL;
}

static void* process_numbers(void* arg) {
  int parity = *(const int*)arg;

  for (;;) {
    pthread_mutex_lock(&mutex);
    while (!has_number || number % 2 != parity) {
      if (finished) {
        pthread_mutex_unlock(&mutex);
        return NULL;
      }
      pthread_cond_wait(&state_changed, &mutex);
    }

    int value = number;
    if (parity == 0) {
      printf("Квадрат: %d -> %d\n", value, value * value);
    } else {
      printf("Куб: %d -> %d\n", value, value * value * value);
    }

    has_number = false;
    pthread_cond_broadcast(&state_changed);
    pthread_mutex_unlock(&mutex);
  }
}

int main(void) {
  pthread_t workers[2];
  pthread_t generator;
  int parities[] = {0, 1};
  int workers_created = 0;
  int rc = 0;

  srand((unsigned int)time(NULL));

  for (; workers_created < 2; workers_created++) {
    rc = pthread_create(&workers[workers_created], NULL, process_numbers,
                        &parities[workers_created]);
    if (rc != 0) {
      break;
    }
  }

  if (rc == 0) {
    rc = pthread_create(&generator, NULL, generate_numbers, NULL);
  }
  if (rc == 0) {
    pthread_join(generator, NULL);
  } else {
    fprintf(stderr, "pthread_create: %s\n", strerror(rc));
  }

  pthread_mutex_lock(&mutex);
  finished = true;
  pthread_cond_broadcast(&state_changed);
  pthread_mutex_unlock(&mutex);

  for (int i = 0; i < workers_created; i++) {
    pthread_join(workers[i], NULL);
  }

  pthread_cond_destroy(&state_changed);
  pthread_mutex_destroy(&mutex);
  return rc == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
