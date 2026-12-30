#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 2) {
    fprintf(2, "Usage: psinfo <pid>\n");
    exit(1);
  }
  int pid = parseint(argv[1]);
  if (pid <= 0) {
    fprintf(2, "Error: Invalid PID.\n");
    exit(1);
  }
  if (psinfo(pid) < 0) {
    fprintf(2, "Error: Process not found.\n");
    exit(1);
  }
  exit(0);
}
