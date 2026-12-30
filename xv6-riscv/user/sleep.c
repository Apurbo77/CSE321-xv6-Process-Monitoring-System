#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 2) {
    fprintf(2, "Usage: sleep <ticks>\n");
    exit(1);
  }
  int ticks = parseint(argv[1]);
  if (ticks < 0) {
    fprintf(2, "Error: Invalid tick count.\n");
    exit(1);
  }
  if (sleep(ticks) < 0)
    exit(1);
  exit(0);
}
