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

int main(int argc, char **argv) {
  int fd0 = -1;
  int fd2 = -1;
  int bytes_read = -1;
  int bytes_written = -1;

  if(-1 == (fd0 = open("fstest0", (O_RDONLY)))) {
    error("ofail");
  }

  if(-1 == (fd2 = open("fstest2", (O_WRONLY | O_CREAT | O_TRUNC)))) {
    error("ofail");
  }

  if(-1 == (bytes_read = read(fd0, buffer, 800))) {
    error("rfail");
  }

  if(-1 == (bytes_written = write(fd2, buffer, bytes_read))){
    error("wfail");
  }

  close(fd0);
  close(fd2);

  cls("     ");
  return 0;
}
