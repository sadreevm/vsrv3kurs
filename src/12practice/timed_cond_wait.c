#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int ready = 0;

void* consumer(void* arg);
void* producer(void* arg);

int main() {
  pthread_t t1, t2;

  pthread_create(&t1, NULL, consumer, NULL);
  pthread_create(&t2, NULL, producer, NULL);

  pthread_join(t1, NULL);
  pthread_join(t2, NULL);

  pthread_mutex_destroy(&mutex);
  pthread_cond_destroy(&cond);

  return 0;
}

void* consumer(void* arg) {
  struct timespec ts;
  int rc = 0;

  pthread_mutex_lock(&mutex);

  // 1. Получаем текущее системное время (CLOCK_REALTIME используется по
  // умолчанию)
  clock_gettime(CLOCK_REALTIME, &ts);
  // 2. Прибавляем нужный таймаут
  ts.tv_sec += 2;

  // Ждем, пока не станет ready == 1 или не истечет время
  while (!ready && rc != ETIMEDOUT) {
    printf("Consumer: жду сигнала (максимум 2 сек)...\n");
    rc = pthread_cond_timedwait(&cond, &mutex, &ts);
  }

  // Можно использовать конструкцию case
  if (ready) {
    printf("Consumer: успех! Данные получены вовремя.\n");
  } else if (rc == ETIMEDOUT) {
    printf("Consumer: таймаут! Данные так и не пришли.\n");
  } else {
    printf("Consumer: произошла ошибка (%d).\n", rc);
  }

  pthread_mutex_unlock(&mutex);
  return NULL;
}

void* producer(void* arg) {
  sleep(4);  // Имитируем долгую работу (дольше таймаута в 2 сек)

  pthread_mutex_lock(&mutex);
  ready = 1;
  printf("Producer: данные готовы, отправляю сигнал.\n");
  pthread_cond_signal(&cond);
  pthread_mutex_unlock(&mutex);

  return NULL;
}