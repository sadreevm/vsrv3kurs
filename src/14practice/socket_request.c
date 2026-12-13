#include <arpa/inet.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

enum { MAX_REQUEST = 4096 };

static int send_all(int fd, const char* data, size_t length) {
  while (length > 0) {
    ssize_t sent = send(fd, data, length, MSG_NOSIGNAL);
    if (sent < 0 && errno == EINTR) {
      continue;
    }
    if (sent <= 0) {
      if (sent == 0) {
        errno = EPIPE;
      }
      perror("send");
      return -1;
    }
    data += sent;
    length -= (size_t)sent;
  }
  return 0;
}

static ssize_t receive(int fd, char* buffer, size_t size) {
  ssize_t received;
  do {
    received = recv(fd, buffer, size, 0);
  } while (received < 0 && errno == EINTR);
  if (received < 0) {
    perror("recv");
  }
  return received;
}

static int handle_request(int fd) {
  char request[MAX_REQUEST + 1];
  size_t used = 0;
  ssize_t received;

  // У потокового сокета границы вызовов send и recv могут различаться.
  while ((received = receive(fd, request + used, sizeof request - used)) > 0) {
    used += (size_t)received;
    if (used > MAX_REQUEST) {
      fprintf(stderr, "Запрос превышает %d байт.\n", MAX_REQUEST);
      return EXIT_FAILURE;
    }
  }
  if (received < 0) {
    return EXIT_FAILURE;
  }

  for (size_t i = 0; i < used; i++) {
    if (request[i] >= 'a' && request[i] <= 'z') {
      request[i] = (char)(request[i] - 'a' + 'A');
    }
  }
  if (send_all(fd, request, used) < 0) {
    return EXIT_FAILURE;
  }
  printf("Сервер обработал %zu байт.\n", used);
  return EXIT_SUCCESS;
}

static int run_server(int fd, const struct sockaddr* address,
                      socklen_t address_size, const char* unix_path) {
  if (bind(fd, address, address_size) < 0) {
    perror("bind");
    return EXIT_FAILURE;
  }

  int status = EXIT_FAILURE;
  if (listen(fd, 1) < 0) {
    perror("listen");
  } else {
    puts("Сервер ждёт подключения.");
    fflush(stdout);
    int client;
    do {
      client = accept(fd, NULL, NULL);
    } while (client < 0 && errno == EINTR);
    if (client < 0) {
      perror("accept");
    } else {
      status = handle_request(client);
      close(client);
    }
  }

  if (unix_path != NULL && unlink(unix_path) < 0) {
    perror("unlink");
    status = EXIT_FAILURE;
  }
  return status;
}

static int run_client(int fd, const struct sockaddr* address,
                      socklen_t address_size, const char* message) {
  if (connect(fd, address, address_size) < 0) {
    perror("connect");
    return EXIT_FAILURE;
  }
  if (send_all(fd, message, strlen(message)) < 0) {
    return EXIT_FAILURE;
  }

  // Сервер получает EOF, а клиент всё ещё может читать ответ.
  if (shutdown(fd, SHUT_WR) < 0) {
    perror("shutdown");
    return EXIT_FAILURE;
  }

  char buffer[1024];
  size_t total = 0;
  ssize_t received;
  while ((received = receive(fd, buffer, sizeof buffer)) > 0) {
    if (fwrite(buffer, 1, (size_t)received, stdout) != (size_t)received) {
      perror("fwrite");
      return EXIT_FAILURE;
    }
    total += (size_t)received;
  }
  if (received < 0) {
    return EXIT_FAILURE;
  }
  if (total != strlen(message)) {
    fprintf(stderr, "Сервер прислал неполный ответ.\n");
    return EXIT_FAILURE;
  }
  putchar('\n');
  return EXIT_SUCCESS;
}

int main(int argc, char** argv) {
  bool server = argc > 1 && strcmp(argv[1], "server") == 0;
  bool client = argc > 1 && strcmp(argv[1], "client") == 0;
  bool unix_domain = argc > 2 && strcmp(argv[2], "unix") == 0;
  bool internet_domain = argc > 2 && strcmp(argv[2], "inet") == 0;
  int expected = (unix_domain ? 4 : 5) + client;

  if ((!server && !client) || (!unix_domain && !internet_domain) ||
      argc != expected) {
    fprintf(stderr,
            "Использование:\n"
            "  %s server unix PATH\n"
            "  %s client unix PATH MESSAGE\n"
            "  %s server inet IPV4 PORT\n"
            "  %s client inet IPV4 PORT MESSAGE\n",
            argv[0], argv[0], argv[0], argv[0]);
    return EXIT_FAILURE;
  }

  const char* message = client ? argv[argc - 1] : NULL;
  if (client && strlen(message) > MAX_REQUEST) {
    fprintf(stderr, "Запрос превышает %d байт.\n", MAX_REQUEST);
    return EXIT_FAILURE;
  }

  struct sockaddr_un unix_address = {.sun_family = AF_UNIX};
  struct sockaddr_in internet_address = {.sin_family = AF_INET};
  const struct sockaddr* address;
  socklen_t address_size;
  if (unix_domain) {
    size_t length = strlen(argv[3]);
    if (length == 0 || length >= sizeof unix_address.sun_path) {
      fprintf(stderr, "Некорректная длина пути UNIX-сокета.\n");
      return EXIT_FAILURE;
    }
    memcpy(unix_address.sun_path, argv[3], length + 1);
    address = (const struct sockaddr*)&unix_address;
    address_size = sizeof unix_address;
  } else {
    char* end;
    long port = strtol(argv[4], &end, 10);
    if (*end != '\0' || port < 1 || port > 65535 ||
        inet_pton(AF_INET, argv[3], &internet_address.sin_addr) != 1) {
      fprintf(stderr, "Укажите IPv4-адрес и порт от 1 до 65535.\n");
      return EXIT_FAILURE;
    }
    internet_address.sin_port = htons((in_port_t)port);
    address = (const struct sockaddr*)&internet_address;
    address_size = sizeof internet_address;
  }

  int fd = socket(unix_domain ? AF_UNIX : AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    perror("socket");
    return EXIT_FAILURE;
  }

  int status = server ? run_server(fd, address, address_size,
                                   unix_domain ? argv[3] : NULL)
                      : run_client(fd, address, address_size, message);
  close(fd);
  return status;
}
