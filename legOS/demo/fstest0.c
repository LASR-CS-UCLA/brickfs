#include <conio.h>
#include <unistd.h>
#include <fcntl.h>

void error(char* err) {
  cputs(err);
  sleep(2);
  cls("     ");
  exit(1);
}

int main(int argc, char **argv) {
  int fd0 = -1;
  int wrote = -1;

  if(-1 == (fd0 = open("fstest0", (O_WRONLY | O_CREAT | O_TRUNC)))) {
    error("ofail");
  }
  
  wrote = write(fd0, "abcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxy\nabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxyabcdefghijklmnopqrstuvwxy\n", 402);

  if(wrote == -1) {
    error("wfail");
  }

  close(fd0);
  cls("     ");

  return 0;
}
