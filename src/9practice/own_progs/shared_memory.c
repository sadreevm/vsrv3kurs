
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  const char* name = "/my_number";
  int fd = shm_open(name, O_CREAT | O_RDWR, 0600);
  if (fd == -1) {
    perror("shm_open");
    return 1;
  }

  if (ftruncate(fd, sizeof(int)) == -1) {
    perror("ftruncate");
    return 1;
  }

  int* number =
      mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

  if (number == MAP_FAILED) {
    perror("mmap");
    return 1;
  }

  *number = 10;
  printf("Parent: number = %d\n", *number);
  fflush(stdout);

  pid_t pid = fork();

  if (pid == -1) {
    perror("fork");
    return 1;
  }

  if (pid == 0) {
    *number *= 2;
    printf("Child: number = %d\n", *number);
    munmap(number, sizeof(int));
    close(fd);
    return 0;
  }

  wait(NULL);
  printf("Parent: result = %d\n", *number);

  munmap(number, sizeof(int));
  close(fd);
  shm_unlink(name);

  return 0;
}
