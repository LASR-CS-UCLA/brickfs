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

  if(-1 == unlink("fstest0")) {
    error("ufail");
  }

  if(-1 == unlink("fstest2")) {
    error("ufail");
  }

  if(-1 == unlink("fstest4")) {
    error("ufail");
  }

  cls("     ");
  return 0;
}
