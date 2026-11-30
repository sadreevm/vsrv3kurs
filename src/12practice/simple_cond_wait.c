#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int ready = 0;  // Условие (предикат)

// Поток-потребитель (ждет сигнал)
void* consumer(void* arg) {
  pthread_mutex_lock(&mutex);

  // Используем while, а не if, для защиты от ложных пробуждений (spurious
  // wakeups)
  while (!ready) {
    printf("Consumer: жду сигнала...\n");
    // Отпускает mutex и усыпляет поток.
    // При пробуждении снова захватывает mutex.
    pthread_cond_wait(&cond, &mutex);
  }

  printf("Consumer: получил сигнал! Обрабатываю данные.\n");
  pthread_mutex_unlock(&mutex);
  return NULL;
}

// Поток-производитель (отправляет сигнал)
void* producer(void* arg) {
  sleep(2);  // Имитация работы

  pthread_mutex_lock(&mutex);
  ready = 1;  // Меняем состояние
  printf("Producer: данные готовы, отправляю сигнал.\n");
  pthread_cond_signal(&cond);  // Будим один ожидающий поток
  pthread_mutex_unlock(&mutex);

  return NULL;
}

int main() {
  pthread_t t1, t2;

  pthread_create(&t1, NULL, consumer, NULL);
  pthread_create(&t2, NULL, producer, NULL);

  pthread_join(t1, NULL);
  pthread_join(t2, NULL);

  // Освобождаем ресурсы
  pthread_mutex_destroy(&mutex);
  pthread_cond_destroy(&cond);

  return 0;
}
