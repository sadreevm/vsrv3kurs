#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CAT_COUNT 5

static const int day_count = 3;
static const int portion = 100;
static const int min_food = 100;
static const int max_food = 1000;

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t day_started = PTHREAD_COND_INITIALIZER;
static pthread_cond_t cats_finished = PTHREAD_COND_INITIALIZER;

static int food;
static int current_day = 0;
static int fed_count = 0;
static bool stopped = false;

static void* eat(void* arg) {
  int id = *(const int*)arg;
  const struct timespec meal_time = {.tv_nsec = 100000000};

  for (int day = 1; day <= day_count; day++) {
    pthread_mutex_lock(&mutex);
    while (current_day < day && !stopped) {
      pthread_cond_wait(&day_started, &mutex);
    }
    if (stopped) {
      pthread_mutex_unlock(&mutex);
      return NULL;
    }

    food -= portion;
    printf("День %d: кот %d взял %d г, осталось %d г.\n", day, id, portion,
           food);
    pthread_mutex_unlock(&mutex);

    nanosleep(&meal_time, NULL);

    pthread_mutex_lock(&mutex);
    printf("День %d: кот %d поел.\n", day, id);
    fed_count++;
    if (fed_count == CAT_COUNT) {
      pthread_cond_signal(&cats_finished);
    }
    pthread_mutex_unlock(&mutex);
  }

  return NULL;
}

int main(void) {
  pthread_t cats[CAT_COUNT];
  int ids[CAT_COUNT];
  int created = 0;

  food = max_food;
  for (; created < CAT_COUNT; created++) {
    ids[created] = created + 1;
    int rc = pthread_create(&cats[created], NULL, eat, &ids[created]);
    if (rc != 0) {
      fprintf(stderr, "pthread_create: %s\n", strerror(rc));
      break;
    }
  }

  pthread_mutex_lock(&mutex);
  if (created == CAT_COUNT) {
    for (int day = 1; day <= day_count; day++) {
      if (food - CAT_COUNT * portion < min_food) {
        printf("День %d: хозяин добавил %d г корма.\n", day, max_food - food);
        food = max_food;
      }
      fed_count = 0;
      current_day = day;
      pthread_cond_broadcast(&day_started);
      while (fed_count < CAT_COUNT) {
        pthread_cond_wait(&cats_finished, &mutex);
      }
    }
  } else {
    stopped = true;
    pthread_cond_broadcast(&day_started);
  }
  pthread_mutex_unlock(&mutex);

  for (int i = 0; i < created; i++) {
    pthread_join(cats[i], NULL);
  }
  pthread_cond_destroy(&cats_finished);
  pthread_cond_destroy(&day_started);
  pthread_mutex_destroy(&mutex);
}
