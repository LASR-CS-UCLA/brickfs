#include <conio.h>
#include <unistd.h>

#include <fcntl.h>

int openTest() {
  int fd;

  cputs("open");
  
  if(-1 != (fd = open("shane", (O_RDWR | O_CREAT)))) {
    cputs("succ ");
  }
  else {
    cputs("fail ");
  }
  sleep(1);
  
  return fd;
}

void writeTest(int fd) {
  int wrote = 0;
  char c[6];

  cputs("write");
  sleep(1);

  if(-1 != (wrote = write(fd, "is cute\n", 8))) {
    c[0] = wrote + '0';
    c[1] = 0;
    cputs(c);
  } else {
    cputs("-1");
  }
  sleep(1);
}
void readTest(int fd) {
  int red = 0;
  char c[6];
  c[5] = 0;

  cputs("read");
  sleep(1);

  if(-1 != (red = read(fd, c , 5))) {
    cputs(c);
  } else {
    cputs("rfail");
  }
  sleep(3);
}

int main(int argc, char **argv) {
  int fd = openTest();
  //  writeTest(fd);

  readTest(fd);

  sleep(3);
  cls("     ");  
  return 0;
}
