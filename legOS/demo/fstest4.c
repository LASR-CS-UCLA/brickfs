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

  if(-1 == rename("fstest3", "fstest4")) {
    error("rfail");
  }

  cls("     ");
  return 0;
}
