#include <conio.h>
#include <unistd.h>

#include <fcntl.h>

char* buffer[1000];

int openTest() {
  int fd;

  cputs("open");
  
  if(-1 != (fd = open("shane", (O_RDWR | O_CREAT)))) {
    cputs("osucc");
  }
  else {
    cputs("ofail");
  }
  
  return fd;
}

void writeTest(int fd) {
  int wrote = 0;
  char c[6];

  cputs("write");

  if(-1 != (wrote = write(fd, "abcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxy\nabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxy\n", 402))) {
    c[0] = wrote + '0';
    c[1] = 0;
    cputs(c);
  } else {
    cputs("-1");
  }
}
void readTest(int fd) {
  int red = 1;
  char c[520];
  int i = 0;
  char swap;
  c[5] = 0;

  cputs("read ");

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
}

int main(int argc, char **argv) {
  int fd = -1;
  int fd2 = -1;

  /*
    fd = openTest();
    
    lseek(fd, 1, SEEK_SET);
    writeTest(fd);
    
    //  fd = openTest();
    // lseek(fd, 0, BFS_SEEK_SET);
    lseek(fd, -1, SEEK_END);
    lseek(fd, -1, SEEK_CUR);
    readTest(fd);
    
    rename("shane", "rob");
    
    unlink("rob");
  */

  fd = open("matt", O_RDONLY);
  fd2 = open("cube", (O_WRONLY | O_TRUNC | O_CREAT));

  if( fd < 0 || fd2 < 0) {
    cputs("ahhhh");
    sleep(2);
  } else {
  
    write(fd2, buffer, read(fd, buffer, 800));
  }

  cls("     ");
  return 0;
}
