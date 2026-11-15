#include <stdio.h>
#include <unistd.h>

#define READ 0
#define WRITE 1

int main(int argc, char* argv[]) {
  if (argc != 3) {
    fprintf(stderr, "err in using: %s command1 command2\n", argv[0]);
    return 1;
  }

  int fd[2];
  if (pipe(fd) == -1) {
    perror("pipe");
    return 1;
  }

  pid_t pid = fork();
  if (pid == -1) {
    perror("fork");
    return 1;
  }

  if (pid > 0) {
    close(fd[READ]);
    if (dup2(fd[WRITE], STDOUT_FILENO) == -1) {
      perror("dup2");
      return 1;
    }
    close(fd[WRITE]);

    execlp(argv[1], argv[1], (char*)NULL);
    perror(argv[1]);
    return 1;
  }

  close(fd[WRITE]);
  if (dup2(fd[READ], STDIN_FILENO) == -1) {
    perror("dup2");
    return 1;
  }
  close(fd[READ]);

  execlp(argv[2], argv[2], (char*)NULL);
  perror(argv[2]);
  return 1;
}