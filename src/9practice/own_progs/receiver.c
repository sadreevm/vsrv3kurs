
#include <stdio.h>
#include <sys/ipc.h>
#include <sys/msg.h>

struct message {
  long type;
  char text[100];
};

int main() {
  int id = msgget(1234, 0666);

  if (id == -1) {
    perror("msgget");
    return 1;
  }

  struct message msg;

  if (msgrcv(id, &msg, sizeof(msg.text), 1, 0) == -1) {
    perror("msgrcv");
    return 1;
  }

  printf("Message received: %s\n", msg.text);

  if (msgctl(id, IPC_RMID, NULL) == -1) {
    perror("msgctl");
    return 1;
  }

  return 0;
}
