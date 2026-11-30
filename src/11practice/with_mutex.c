#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct employee {
  int number;
  int id;
  char first_name[20];
  char last_name[30];
  char department[30];
  int room_number;
};

struct employee employee_of_the_day;

/* Инициализируем мьютекс */
pthread_mutex_t emp_mutex = PTHREAD_MUTEX_INITIALIZER;

void* promote_danny(void* arg) {
  while (1) {
    pthread_mutex_lock(&emp_mutex);  // Запираем доступ

    employee_of_the_day.number = 1;
    employee_of_the_day.id = 12345;
    strcpy(employee_of_the_day.first_name, "Danny");
    strcpy(employee_of_the_day.last_name, "Cohen");
    strcpy(employee_of_the_day.department, "Accounting");
    employee_of_the_day.room_number = 101;

    pthread_mutex_unlock(&emp_mutex);  // Открываем доступ
  }
}

void* promote_misha(void* arg) {
  while (1) {
    pthread_mutex_lock(&emp_mutex);  // Запираем доступ

    employee_of_the_day.number = 2;
    employee_of_the_day.id = 54321;
    strcpy(employee_of_the_day.first_name, "Misha");
    strcpy(employee_of_the_day.last_name, "Ivanov");
    strcpy(employee_of_the_day.department, "Engineering");
    employee_of_the_day.room_number = 202;

    pthread_mutex_unlock(&emp_mutex);  // Открываем доступ
  }
}

void* check_consistency(void* arg) {
  struct employee worker;
  int errors = 0;
  int itterations = 0;

  for (int i = 0; i < 100000; i++) {
    pthread_mutex_lock(&emp_mutex);  // Читаем тоже под замком!
    worker = employee_of_the_day;
    pthread_mutex_unlock(&emp_mutex);

    if (worker.number == 1) {
      if (worker.id != 12345 || strcmp(worker.first_name, "Danny") != 0 ||
          strcmp(worker.last_name, "Cohen") != 0 ||
          strcmp(worker.department, "Accounting") != 0 ||
          worker.room_number != 101) {
        printf("ОШИБКА: данные перемешались!\n");
        errors++;
      }
    } else if (worker.number == 2) {
      if (worker.id != 54321 || strcmp(worker.first_name, "Misha") != 0 ||
          strcmp(worker.last_name, "Ivanov") != 0 ||
          strcmp(worker.department, "Engineering") != 0 ||
          worker.room_number != 202) {
        printf("ОШИБКА: данные перемешались!\n");
        errors++;
      }
    }

    itterations++;
  }

  printf("Проверка завершена. Всего итераций: %d\n", itterations);
  printf("Проверка завершена. Найдено несоответствий: %d\n", errors);
  exit(0);
}

int main() {
  pthread_t t1, t2, t3;

  employee_of_the_day.number = 1;
  employee_of_the_day.id = 12345;
  strcpy(employee_of_the_day.first_name, "Danny");
  strcpy(employee_of_the_day.last_name, "Cohen");
  strcpy(employee_of_the_day.department, "Accounting");
  employee_of_the_day.room_number = 101;

  pthread_create(&t1, NULL, promote_danny, NULL);
  pthread_create(&t2, NULL, promote_misha, NULL);
  pthread_create(&t3, NULL, check_consistency, NULL);

  pthread_join(t3, NULL);
  return 0;
}
