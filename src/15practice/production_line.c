#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum stock_kind { PART_A, PART_B, PART_C, MODULE, STOCK_COUNT };

struct producer {
  enum stock_kind stock;
  char name;
  unsigned int seconds;
};

static const int product_count = 3;
static sem_t stock[STOCK_COUNT];

static void take_one(enum stock_kind kind) {
  while (sem_wait(&stock[kind]) == -1) {
    if (errno != EINTR) {
      perror("sem_wait");
      exit(EXIT_FAILURE);
    }
  }
}

static void add_one(enum stock_kind kind) {
  if (sem_post(&stock[kind]) == -1) {
    perror("sem_post");
    exit(EXIT_FAILURE);
  }
}

static void* make_parts(void* arg) {
  const struct producer* producer = arg;

  for (int i = 1; i <= product_count; i++) {
    unsigned int remaining = producer->seconds;
    while (remaining > 0) {
      remaining = sleep(remaining);
    }
    printf("Деталь %c №%d готова.\n", producer->name, i);
    add_one(producer->stock);
  }
  return NULL;
}

static void* assemble_modules(void* arg) {
  (void)arg;
  for (int i = 1; i <= product_count; i++) {
    take_one(PART_A);
    take_one(PART_B);
    printf("Модуль №%d собран из A и B.\n", i);
    add_one(MODULE);
  }
  return NULL;
}

static void* assemble_products(void* arg) {
  (void)arg;
  for (int i = 1; i <= product_count; i++) {
    take_one(MODULE);
    take_one(PART_C);
    printf("Изделие №%d собрано из модуля и C.\n", i);
  }
  return NULL;
}

static void check_pthread(int rc, const char* operation) {
  if (rc != 0) {
    fprintf(stderr, "%s: %s\n", operation, strerror(rc));
    exit(EXIT_FAILURE);
  }
}

int main(void) {
  struct producer producers[] = {
      {PART_A, 'A', 1}, {PART_B, 'B', 2}, {PART_C, 'C', 3}};
  pthread_t part_threads[sizeof producers / sizeof producers[0]];
  pthread_t module_thread;
  pthread_t product_thread;

  for (int i = 0; i < STOCK_COUNT; i++) {
    if (sem_init(&stock[i], 0, 0) == -1) {
      perror("sem_init");
      return EXIT_FAILURE;
    }
  }
  for (size_t i = 0; i < sizeof producers / sizeof producers[0]; i++) {
    check_pthread(
        pthread_create(&part_threads[i], NULL, make_parts, &producers[i]),
        "pthread_create");
  }
  check_pthread(pthread_create(&module_thread, NULL, assemble_modules, NULL),
                "pthread_create");
  check_pthread(pthread_create(&product_thread, NULL, assemble_products, NULL),
                "pthread_create");

  for (size_t i = 0; i < sizeof producers / sizeof producers[0]; i++) {
    check_pthread(pthread_join(part_threads[i], NULL), "pthread_join");
  }
  check_pthread(pthread_join(module_thread, NULL), "pthread_join");
  check_pthread(pthread_join(product_thread, NULL), "pthread_join");
  for (int i = 0; i < STOCK_COUNT; i++) {
    if (sem_destroy(&stock[i]) == -1) {
      perror("sem_destroy");
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}
