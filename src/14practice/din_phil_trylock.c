#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PHILOSOPHER_COUNT 5

static pthread_mutex_t forks[PHILOSOPHER_COUNT];
static pthread_mutex_t table_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t forks_changed = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t food_mutex = PTHREAD_MUTEX_INITIALIZER;
static int food = 50;

static int take_dish(void) {
  pthread_mutex_lock(&food_mutex);
  int dish = food;
  if (food > 0) {
    food--;
  }
  pthread_mutex_unlock(&food_mutex);
  return dish;
}

static void take_forks(int right, int left) {
  pthread_mutex_lock(&table_mutex);
  for (;;) {
    int rc = pthread_mutex_trylock(&forks[right]);
    if (rc == 0) {
      rc = pthread_mutex_trylock(&forks[left]);
      if (rc == 0) {
        break;
      }
      pthread_mutex_unlock(&forks[right]);
    }

    if (rc != EBUSY) {
      fprintf(stderr, "pthread_mutex_trylock: %s\n", strerror(rc));
      exit(EXIT_FAILURE);
    }

    pthread_cond_wait(&forks_changed, &table_mutex);
  }
  pthread_mutex_unlock(&table_mutex);
}

static void put_forks(int right, int left) {
  pthread_mutex_lock(&table_mutex);
  pthread_mutex_unlock(&forks[left]);
  pthread_mutex_unlock(&forks[right]);

  pthread_cond_broadcast(&forks_changed);
  pthread_mutex_unlock(&table_mutex);
}

static void* philosopher(void* arg) {
  int id = *(const int*)arg;
  int right = id;
  int left = (id + 1) % PHILOSOPHER_COUNT;
  const struct timespec think_time = {.tv_nsec = 10000000};
  const struct timespec meal_time = {.tv_nsec = 30000000};

  for (;;) {
    nanosleep(&think_time, NULL);

    take_forks(right, left);

    int dish = take_dish();
    if (dish > 0) {
      printf("Философ %d ест порцию %d (вилки %d и %d).\n", id, dish, right,
             left);
      nanosleep(&meal_time, NULL);
    }

    put_forks(right, left);
    if (dish == 0) {
      break;
    }
  }

  printf("Философ %d закончил.\n", id);
  return NULL;
}

int main(void) {
  pthread_t threads[PHILOSOPHER_COUNT];
  int ids[PHILOSOPHER_COUNT];
  int initialized = 0;
  int created = 0;
  int status = EXIT_SUCCESS;

  for (; initialized < PHILOSOPHER_COUNT; initialized++) {
    int rc = pthread_mutex_init(&forks[initialized], NULL);
    if (rc != 0) {
      fprintf(stderr, "pthread_mutex_init: %s\n", strerror(rc));
      status = EXIT_FAILURE;
      break;
    }
  }

  if (status == EXIT_SUCCESS) {
    for (; created < PHILOSOPHER_COUNT; created++) {
      ids[created] = created;
      int rc =
          pthread_create(&threads[created], NULL, philosopher, &ids[created]);
      if (rc != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(rc));
        status = EXIT_FAILURE;
        break;
      }
    }
  }

  for (int i = 0; i < created; i++) {
    pthread_join(threads[i], NULL);
  }
  for (int i = 0; i < initialized; i++) {
    pthread_mutex_destroy(&forks[i]);
  }
  pthread_mutex_destroy(&food_mutex);
  pthread_cond_destroy(&forks_changed);
  pthread_mutex_destroy(&table_mutex);

  return status;
}
