#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
int shared_resource = 0;

/* Жадные потоки: захватывают мьютекс, долго работают и тут же хватают его снова
 */
void* greedy_worker(void* arg) {
  int id = *(int*)arg;

  for (int i = 0; i < 5; i++) {
    pthread_mutex_lock(&mutex);
    printf("[Жадный поток %d] Захватил ресурс (шаг %d)\n", id, i + 1);

    /* Имитируем долгую работу внутри критической секции */
    usleep(200000);  // 0.2 сек держит замок
    shared_resource++;

    pthread_mutex_unlock(&mutex);
    /* Не даём ни секунды передышки — цикл сразу идёт на новую итерацию и снова
     * вызывает lock! */
  }
  return NULL;
}

/* Вежливый (голодающий) поток: пытается получить доступ, но постоянно не
 * успевает */
void* starving_worker(void* arg) {
  /* Даём жадным потокам стартовать первыми на 10 миллисекунд */
  usleep(10000);

  printf("---> [Голодающий поток] Пытаюсь получить доступ к ресурсу...\n");

  pthread_mutex_lock(&mutex);
  printf(
      "---> [Голодающий поток] НАКОНЕЦ-ТО получил доступ! shared_resource = "
      "%d\n",
      shared_resource);
  pthread_mutex_unlock(&mutex);

  return NULL;
}

int main() {
  pthread_t g1, g2, s1;
  int id1 = 1, id2 = 2;

  pthread_create(&g1, NULL, greedy_worker, &id1);
  pthread_create(&g2, NULL, greedy_worker, &id2);
  pthread_create(&s1, NULL, starving_worker, NULL);

  pthread_join(g1, NULL);
  pthread_join(g2, NULL);
  pthread_join(s1, NULL);

  return 0;
}
