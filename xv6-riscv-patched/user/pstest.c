#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 2) {
    fprintf(2, "Usage: pstest <n>\n");
    exit(1);
  }
  int n = parseint(argv[1]);
  if (n < 1 || n > 5) {
    fprintf(2, "Error: Number of children must be between 1 and 5.\n");
    exit(1);
  }

  printf("Creating %d child processes...\n", n);
  int created = 0;
  while (created < n) {
    int pid = fork();
    if (pid < 0) {
      fprintf(2, "Error: fork failed.\n");
      break;
    }
    if (pid == 0) {
      printf("Child created. PID: %d\n", getpid());
      sleep(200);
      exit(0);
    }
    created++;
    // Give each child time to print its PID on the shared console.
    if (created < n)
      sleep(1);
  }

  for (int i = 0; i < created; i++) {
    if (wait(0) < 0) {
      fprintf(2, "Error: wait failed.\n");
      exit(1);
    }
  }
  if (created > 0)
    printf("All child processes have terminated.\n");
  if (created != n)
    exit(1);
  exit(0);
}
