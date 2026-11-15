#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

int main() {
  const char* fifo_path = "/tmp/my_fifo";
  char buf[64];

  int fd = open(fifo_path, O_RDONLY);      // Открытие FIFO для чтения
  read(fd, buf, sizeof(buf));              // Чтение данных из FIFO
  printf("Получено в reader: %s\n", buf);  // Вывод полученного сообщения
  close(fd);                               // Закрытие дескриптора файла
  unlink(fifo_path);                       // Удаление FIFO после использования
  return 0;
}