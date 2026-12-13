#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CAPACITY = 10, MESSAGE_LIMIT = 80 };

typedef struct {
  char messages[CAPACITY][MESSAGE_LIMIT + 1];
  size_t read_index;
  size_t write_index;
  size_t waiting_put;
  size_t waiting_get;
  bool dropped;
  pthread_mutex_t mutex;
  sem_t free_slots;
  sem_t ready_messages;
} queue;

static void check_pthread(int rc, const char* operation) {
  if (rc != 0) {
    fprintf(stderr, "%s: %s\n", operation, strerror(rc));
    exit(EXIT_FAILURE);
  }
}

static void check_sem(int rc, const char* operation) {
  if (rc == -1) {
    perror(operation);
    exit(EXIT_FAILURE);
  }
}

static void wait_sem(sem_t* sem) {
  int rc;
  do {
    rc = sem_wait(sem);
  } while (rc == -1 && errno == EINTR);
  check_sem(rc, "sem_wait");
}

void mymsginit(queue* q) {
  *q = (queue){0};
  check_pthread(pthread_mutex_init(&q->mutex, NULL), "pthread_mutex_init");
  check_sem(sem_init(&q->free_slots, 0, CAPACITY), "sem_init");
  check_sem(sem_init(&q->ready_messages, 0, 0), "sem_init");
}

void mymsgdrop(queue* q) {
  pthread_mutex_lock(&q->mutex);
  if (!q->dropped) {
    q->dropped = true;
    for (size_t i = 0; i < q->waiting_put; i++) {
      check_sem(sem_post(&q->free_slots), "sem_post");
    }
    for (size_t i = 0; i < q->waiting_get; i++) {
      check_sem(sem_post(&q->ready_messages), "sem_post");
    }
  }
  pthread_mutex_unlock(&q->mutex);
}

void mymsgdestroy(queue* q) {
  check_sem(sem_destroy(&q->ready_messages), "sem_destroy");
  check_sem(sem_destroy(&q->free_slots), "sem_destroy");
  check_pthread(pthread_mutex_destroy(&q->mutex), "pthread_mutex_destroy");
}

static bool wait_for_queue(queue* q, sem_t* sem, size_t* waiting) {
  pthread_mutex_lock(&q->mutex);
  if (q->dropped) {
    pthread_mutex_unlock(&q->mutex);
    return false;
  }

  (*waiting)++;
  pthread_mutex_unlock(&q->mutex);
  wait_sem(sem);

  pthread_mutex_lock(&q->mutex);
  (*waiting)--;
  if (q->dropped) {
    pthread_mutex_unlock(&q->mutex);
    return false;
  }
  return true;
}

int mymsgput(queue* q, char* msg) {
  if (!wait_for_queue(q, &q->free_slots, &q->waiting_put)) {
    return 0;
  }

  size_t length = strnlen(msg, MESSAGE_LIMIT);
  char* slot = q->messages[q->write_index];
  memcpy(slot, msg, length);
  slot[length] = '\0';
  q->write_index = (q->write_index + 1) % CAPACITY;

  check_sem(sem_post(&q->ready_messages), "sem_post");
  pthread_mutex_unlock(&q->mutex);
  return (int)length;
}

int mymsgget(queue* q, char* buf, size_t bufsize) {
  if (!wait_for_queue(q, &q->ready_messages, &q->waiting_get)) {
    return 0;
  }

  size_t length = 0;
  if (bufsize > 0) {
    const char* slot = q->messages[q->read_index];
    length = strnlen(slot, bufsize - 1);
    memcpy(buf, slot, length);
    buf[length] = '\0';
  }
  // при обрезке сообщения ячейка освобождается целиком
  q->read_index = (q->read_index + 1) % CAPACITY;
  check_sem(sem_post(&q->free_slots), "sem_post");
  pthread_mutex_unlock(&q->mutex);
  return (int)length;
}

enum { THREADS_PER_ROLE = 2, MESSAGES_PER_PRODUCER = 12 };

static queue messages;
static pthread_barrier_t first_read;

static void* produce(void* arg) {
  int id = *(const int*)arg;
  char message[MESSAGE_LIMIT + 1];
  for (int i = 1; i <= MESSAGES_PER_PRODUCER; i++) {
    snprintf(message, sizeof message, "Производитель %d, сообщение %d", id, i);
    mymsgput(&messages, message);
  }
  return NULL;
}

static void* consume(void* arg) {
  int id = *(const int*)arg;
  char message[MESSAGE_LIMIT + 1];

  int length = mymsgget(&messages, message, sizeof message);
  int rc = pthread_barrier_wait(&first_read);
  if (rc != PTHREAD_BARRIER_SERIAL_THREAD) {
    check_pthread(rc, "pthread_barrier_wait");
  }

  while (length > 0) {
    printf("Потребитель %d получил: %s\n", id, message);
    length = mymsgget(&messages, message, sizeof message);
  }
  // получив пустое сообщение, закрываем очередь и будим второго потребителя
  mymsgdrop(&messages);
  printf("Потребитель %d завершил работу.\n", id);
  return NULL;
}

int main(void) {
  pthread_t producers[THREADS_PER_ROLE], consumers[THREADS_PER_ROLE];
  int ids[] = {1, 2};
  char end_message[] = "";

  mymsginit(&messages);
  check_pthread(pthread_barrier_init(&first_read, NULL, THREADS_PER_ROLE),
                "pthread_barrier_init");

  for (int i = 0; i < THREADS_PER_ROLE; i++) {
    check_pthread(pthread_create(&consumers[i], NULL, consume, &ids[i]),
                  "pthread_create");
    check_pthread(pthread_create(&producers[i], NULL, produce, &ids[i]),
                  "pthread_create");
  }

  for (int i = 0; i < THREADS_PER_ROLE; i++) {
    check_pthread(pthread_join(producers[i], NULL), "pthread_join");
  }
  mymsgput(&messages, end_message);

  for (int i = 0; i < THREADS_PER_ROLE; i++) {
    check_pthread(pthread_join(consumers[i], NULL), "pthread_join");
  }
  check_pthread(pthread_barrier_destroy(&first_read),
                "pthread_barrier_destroy");
  mymsgdestroy(&messages);
  return EXIT_SUCCESS;
}
