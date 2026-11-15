#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main() {
  int fd[2];
  pipe(fd);  // Создание канала, возвращает fd[0] для чтения и fd[1] для записи

  if (fork() == 0) {
    // Дочерний процесс: читает данные
    close(fd[1]);  // Закрытие неиспользуемого конца записи
    char buf[64];
    read(fd[0], buf, sizeof(buf));
    printf("Получено в потомке: %s\n", buf);
    close(fd[0]);
  } else {
    // Родительский процесс: пишет данные
    close(fd[0]);  // Закрытие неиспользуемого конца чтения
    const char* msg = "Привет через pipe!";
    write(fd[1], msg, strlen(msg) + 1);
    close(fd[1]);
  }
  return 0;
}
