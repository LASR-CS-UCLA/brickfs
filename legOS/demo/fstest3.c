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
  int fd3 = -1;
  int bytes_read = -1;
  int bytes_written = -1;

  if(-1 == (fd0 = open("fstest0", (O_RDONLY)))) {
    error("ofail");
  }

  if(-1 == (fd3 = open("fstest3", (O_WRONLY | O_CREAT | O_TRUNC)))) {
    error("ofail");
  }

  if(-1 == lseek(fd0, 175, SEEK_SET)) {
    error("sfail");
  }
  
  if(-1 == (bytes_read = read(fd0, buffer, 26))) {
    error("rfail");
  }

  if(-1 == (bytes_written = write(fd3, buffer, bytes_read))){
    error("wfail");
  }

  if(-1 == lseek(fd0, -26, SEEK_END)) {
    error("sfail");
  }

  if(-1 == (bytes_read = read(fd0, buffer, 26))) {
    error("rfail");
  }

  if(-1 == (bytes_written = write(fd3, buffer, bytes_read))){
    error("wfail");
  }

  close(fd0);
  close(fd3);

  cls("     ");
  return 0;
}
