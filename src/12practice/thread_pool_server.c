#define _GNU_SOURCE
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NUM_HANDLER_THREADS 3

static const int request_count = 600;
static pthread_mutex_t request_mutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
static pthread_cond_t got_request = PTHREAD_COND_INITIALIZER;
static bool finished = false;

struct request {
  int number;
  struct request* next;
};

static struct request* requests;
static struct request* last_request;

static bool add_request(int number) {
  struct request* request = malloc(sizeof *request);
  if (request == NULL) {
    perror("malloc");
    return false;
  }

  request->number = number;
  request->next = NULL;

  pthread_mutex_lock(&request_mutex);
  if (last_request == NULL) {
    requests = request;
  } else {
    last_request->next = request;
  }
  last_request = request;
  pthread_cond_signal(&got_request);
  pthread_mutex_unlock(&request_mutex);
  return true;
}

static struct request* get_request(void) {
  // Функция может вызываться и при уже захваченном мьютексе.
  pthread_mutex_lock(&request_mutex);
  struct request* request = requests;
  if (request != NULL) {
    requests = request->next;
    if (requests == NULL) {
      last_request = NULL;
    }
  }
  pthread_mutex_unlock(&request_mutex);
  return request;
}

static void handle_request(const struct request* request, int thread_id) {
  printf("Поток %d обработал запрос %d.\n", thread_id, request->number);
}

static void* handle_requests_loop(void* arg) {
  int thread_id = *(const int*)arg;

  for (;;) {
    pthread_mutex_lock(&request_mutex);
    while (requests == NULL && !finished) {
      // При ожидании мьютекс захвачен ровно один раз.
      pthread_cond_wait(&got_request, &request_mutex);
    }

    if (requests == NULL) {
      pthread_mutex_unlock(&request_mutex);
      return NULL;
    }

    struct request* request = get_request();
    pthread_mutex_unlock(&request_mutex);

    // Запрос уже извлечён, поэтому обработка не блокирует очередь.
    handle_request(request, thread_id);
    free(request);
  }
}

int main(void) {
  pthread_t threads[NUM_HANDLER_THREADS];
  int thread_ids[NUM_HANDLER_THREADS];
  int created = 0;
  int status = EXIT_SUCCESS;

  for (; created < NUM_HANDLER_THREADS; created++) {
    thread_ids[created] = created;
    int rc = pthread_create(&threads[created], NULL, handle_requests_loop,
                            &thread_ids[created]);
    if (rc != 0) {
      fprintf(stderr, "pthread_create: %s\n", strerror(rc));
      status = EXIT_FAILURE;
      break;
    }
  }

  if (status == EXIT_SUCCESS) {
    const struct timespec delay = {.tv_nsec = 10};
    for (int i = 0; i < request_count; i++) {
      if (!add_request(i)) {
        status = EXIT_FAILURE;
        break;
      }
      if (rand() > 3 * (RAND_MAX / 4)) {
        nanosleep(&delay, NULL);
      }
    }
  }

  pthread_mutex_lock(&request_mutex);
  finished = true;
  pthread_cond_broadcast(&got_request);
  pthread_mutex_unlock(&request_mutex);

  for (int i = 0; i < created; i++) {
    pthread_join(threads[i], NULL);
  }

  pthread_cond_destroy(&got_request);
  pthread_mutex_destroy(&request_mutex);
  if (status == EXIT_SUCCESS) {
    puts("Все запросы обработаны.");
  }
  return status;
}
