#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  int fd[2];
  pipe(fd);

  if (fork() == 0) {
    close(fd[0]);
    dup2(fd[1], STDOUT_FILENO);
    close(fd[1]);

    execlp("who", "who", NULL);
  }

  if (fork() == 0) {
    close(fd[1]);
    dup2(fd[0], STDIN_FILENO);
    close(fd[0]);

    execlp("wc", "wc", "-l", NULL);
  }

  close(fd[0]);
  close(fd[1]);
  wait(NULL);
  wait(NULL);

  return 0;
}
