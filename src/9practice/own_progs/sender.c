
#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>

struct message {
  long type;
  char text[100];
};

int main() {
  int id = msgget(1234, IPC_CREAT | 0666);

  if (id == -1) {
    perror("msgget");
    return 1;
  }

  struct message msg;
  msg.type = 1;

  strcpy(msg.text, "Hello from sender!");

  if (msgsnd(id, &msg, strlen(msg.text) + 1, 0) == -1) {
    perror("msgsnd");
    return 1;
  }

  printf("Message sent: %s\n", msg.text);

  return 0;
}
