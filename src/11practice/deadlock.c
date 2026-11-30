#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;

/* Поток 1: сначала берёт mutex1, потом пытается взять mutex2 */
void* thread1_func(void* arg) {
  pthread_mutex_lock(&mutex1);
  printf("[Поток 1] Захватил mutex1. Иду за mutex2...\n");

  /* Небольшая пауза, чтобы Поток 2 точно успел захватить mutex2 */
  sleep(1);

  pthread_mutex_lock(&mutex2);
  printf("[Поток 1] Захватил оба мьютекса!\n");

  pthread_mutex_unlock(&mutex2);
  pthread_mutex_unlock(&mutex1);
  return NULL;
}

/* Поток 2: сначала берёт mutex2, потом пытается взять mutex1 */
void* thread2_func(void* arg) {
  pthread_mutex_lock(&mutex2);
  printf("[Поток 2] Захватил mutex2. Иду за mutex1...\n");

  /* Небольшая пауза, чтобы Поток 1 точно успел захватить mutex1 */
  sleep(1);

  pthread_mutex_lock(&mutex1);
  printf("[Поток 2] Захватил оба мьютекса!\n");

  pthread_mutex_unlock(&mutex1);
  pthread_mutex_unlock(&mutex2);
  return NULL;
}

int main() {
  pthread_t t1, t2;

  pthread_create(&t1, NULL, thread1_func, NULL);
  pthread_create(&t2, NULL, thread2_func, NULL);

  /* main будет ждать бесконечно, пока вы не нажмёте Ctrl+C */
  pthread_join(t1, NULL);
  pthread_join(t2, NULL);

  printf(
      "Программа успешно завершена!\n");  // Эта строчка никогда не выполнится
  return 0;
}
