#include <conio.h>
#include <unistd.h>
#include <fcntl.h>

char* buffer[1000];

void error(char* err) {
  cputs(err);
  sleep(2);
  cls("     ");
  exit(1);
}

void display(char* c, int len) {
  int i = 0;
  char swap;

  cputs("     ");

  for(i = 0; i < len; ++i) {
    swap = c[i + 4];
    c[i + 4] = 0;
    cputs(c+i);
    c[i + 4] = swap;
    msleep(500);
  }
}

int main(int argc, char **argv) {
  int fd = -1;
  int bytes_read = -1;
  
  memset(buffer, ' ', 1000);

  if(-1 == (fd = open("fstest1", (O_RDONLY)))) {
    error("ofail");
  }
  
  if(-1 == (bytes_read = read(fd, buffer, 800))) {
    error("rfail");
  }

  display(buffer, bytes_read);

  close(fd);

  cls("     ");
  return 0;
}
