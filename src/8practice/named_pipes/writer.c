#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main() {
  const char* fifo_path = "/tmp/my_fifo";
  mkfifo(fifo_path, 0666);  // Создание именованного канала (FIFO)

  int fd = open(fifo_path, O_WRONLY);  // Открытие FIFO для записи
  const char* message = "Hello from writer!";
  write(fd, message, strlen(message) + 1);  // Запись сообщения в FIFO
  close(fd);                                // Закрытие дескриптора файла
  return 0;
}