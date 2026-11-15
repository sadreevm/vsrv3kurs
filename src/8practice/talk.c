#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define READ 0
#define WRITE 1

int main(void) {
  int fd[2];
  char buffer[128];
  const char* msg = "Hello from child!";

  if (pipe(fd) == -1) {
    perror("pipe");
    return 1;
  }

  pid_t pid = fork();
  if (pid == -1) {
    perror("fork");
    return 1;
  }

  if (pid == 0) {
    close(fd[READ]);

    if (write(fd[WRITE], msg, strlen(msg)) == -1) {
      perror("write");
      return 1;
    }

    close(fd[WRITE]);
  } else {
    close(fd[WRITE]);

    ssize_t bytesRead = read(fd[READ], buffer, sizeof buffer - 1);
    close(fd[READ]);

    if (bytesRead == -1) {
      perror("read");
      return 1;
    }

    buffer[bytesRead] = '\0';
    puts(buffer);
  }

  return 0;
}