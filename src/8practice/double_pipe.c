#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  int p2c[2];
  int c2p[2];
  pipe(p2c);
  pipe(c2p);

  if (fork() == 0) {
    close(p2c[1]);
    close(c2p[0]);

    int num;
    read(p2c[0], &num, sizeof(num));
    num = num * 2;
    write(c2p[1], &num, sizeof(num));

    close(p2c[0]);
    close(c2p[1]);
  } else {
    close(p2c[0]);
    close(c2p[1]);

    int val = 21;
    int res;
    write(p2c[1], &val, sizeof(val));
    read(c2p[0], &res, sizeof(res));
    printf("Parent sent: %d, received: %d\n", val, res);

    close(p2c[1]);
    close(c2p[0]);
    wait(NULL);
  }

  return 0;
}
