#include <conio.h>
#include <unistd.h>

#include <fcntl.h>

int openTest() {
  int fd;

  cputs("open");
  
  if(-1 != (fd = open("shane", (O_RDWR | O_CREAT)))) {
    cputs("osucc");
  }
  else {
    cputs("ofail");
  }
  sleep(1);
  
  return fd;
}

void writeTest(int fd) {
  int wrote = 0;
  char c[6];

  cputs("write");
  sleep(1);

  if(-1 != (wrote = write(fd, "abcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxy\nabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxy\n", 402))) {
    c[0] = wrote + '0';
    c[1] = 0;
    cputs(c);
  } else {
    cputs("-1");
  }
  sleep(1);
}
void readTest(int fd) {
  int red = 1;
  char c[520];
  int i = 0;
  char swap;
  c[5] = 0;

  cputs("read ");
  sleep(1);

  while(red > 0) {
    if(-1 != (red = read(fd, c , 402))) {
      for(i = 0; i < red; i+=5) {
	swap = c[i + 5];
	c[i + 5] = 0;
	cputs(c+i);
	c[i + 5] = swap;
	msleep(100);
      }
    } else {
      cputs("rfail");
    }
  }
  sleep(3);
}

int main(int argc, char **argv) {
  int fd = openTest();
  lseek(fd, 1, BFS_SEEK_SET);
  writeTest(fd);

  //  fd = openTest();
  lseek(fd, 1, BFS_SEEK_CUR | BFS_SEEK_BCK);
  readTest(fd);

  sleep(3);
  cls("     ");  
  return 0;
}
