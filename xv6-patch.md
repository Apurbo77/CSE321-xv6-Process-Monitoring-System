# xv6 process monitoring

This view shows the final code from the [original patch](Project_Sec%2021_Group%206.patch). New programs appear in full. For existing files, each excerpt links to its location in the complete source. The Makefile now defaults to one CPU instead of three.

## Makefile

[Lines 154-160](xv6-riscv/Makefile#L154-L160)

~~~makefile
	$U/_ps\
	$U/_sleep\
	$U/_psinfo\
	$U/_psfilter\
	$U/_pscount\
	$U/_psstat\
	$U/_pstest\
~~~

[Lines 182-182](xv6-riscv/Makefile#L182-L182)

~~~makefile
CPUS := 1
~~~

## kernel/proc.c

[Lines 673-753](xv6-riscv/kernel/proc.c#L673-L753)

~~~c
static char *statename[] = {
  [UNUSED] = "UNUSED",     [USED] = "USED",       [SLEEPING] = "SLEEPING",
  [RUNNABLE] = "RUNNABLE", [RUNNING] = "RUNNING", [ZOMBIE] = "ZOMBIE",
};

int
procinfo(int pid)
{
  if (pid <= 0)
    return -1;

  for (struct proc *p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->state != UNUSED && p->pid == pid) {
      printk("Process ID : %d\nProcess Name : %s\n"
             "Process State : %s\nMemory Size : %lu bytes\n",
             p->pid, p->name, statename[p->state], p->sz);
      release(&p->lock);
      return 0;
    }
    release(&p->lock);
  }
  return -1;
}

int
procfilter(int state)
{
  int matches = 0;
  if (state < USED || state > ZOMBIE)
    return -1;

  for (struct proc *p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->state == state) {
      if (matches == 0)
        printk("PID\tSTATE\t\tNAME\n");
      printk("%d\t%s\t%s%s\n", p->pid, statename[state],
             strlen(statename[state]) < 8 ? "\t" : "", p->name);
      matches++;
    }
    release(&p->lock);
  }
  return matches;
}

int
proccount(void)
{
  int count = 0;
  for (struct proc *p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    if (p->state != UNUSED)
      count++;
    release(&p->lock);
  }
  return count;
}

void
procstat(void)
{
  int count[ZOMBIE + 1] = {0};
  int allocated = 0;

  for (struct proc *p = proc; p < &proc[NPROC]; p++) {
    acquire(&p->lock);
    count[p->state]++;
    release(&p->lock);
  }
  for (int i = USED; i <= ZOMBIE; i++)
    allocated += count[i];

  printk("Process Table Statistics\n");
  printk("Total Process Slots : %d\n", NPROC);
  printk("Allocated Processes : %d\n", allocated);
  for (int i = USED; i <= ZOMBIE; i++)
    printk("%s : %d\n", statename[i], count[i]);
  printk("UNUSED : %d\n", count[UNUSED]);
}

~~~

## kernel/syscall.c

[Lines 106-110](xv6-riscv/kernel/syscall.c#L106-L110)

~~~c
extern uint64 sys_ps(void);
extern uint64 sys_psinfo(void);
extern uint64 sys_psfilter(void);
extern uint64 sys_pscount(void);
extern uint64 sys_psstat(void);
~~~

[Lines 138-142](xv6-riscv/kernel/syscall.c#L138-L142)

~~~c
  [SYS_ps]      = sys_ps,
  [SYS_psinfo]  = sys_psinfo,
  [SYS_psfilter] = sys_psfilter,
  [SYS_pscount] = sys_pscount,
  [SYS_psstat]  = sys_psstat,
~~~

## kernel/syscall.h

[Lines 24-29](xv6-riscv/kernel/syscall.h#L24-L29)

~~~c
#define SYS_ps       23
#define SYS_psinfo   24
#define SYS_psfilter 25
#define SYS_pscount  26
#define SYS_psstat   27
#define SYS_sleep    SYS_pause
~~~

## kernel/sysproc.c

[Lines 10-14](xv6-riscv/kernel/sysproc.c#L10-L14)

~~~c
extern int procinfo(int);
extern int procfilter(int);
extern int proccount(void);
extern void procstat(void);

~~~

[Lines 118-153](xv6-riscv/kernel/sysproc.c#L118-L153)

~~~c

uint64
sys_ps(void)
{
  procdump();
  return 0;
}

uint64
sys_psinfo(void)
{
  int pid;
  argint(0, &pid);
  return procinfo(pid);
}

uint64
sys_psfilter(void)
{
  int state;
  argint(0, &state);
  return procfilter(state);
}

uint64
sys_pscount(void)
{
  return proccount();
}

uint64
sys_psstat(void)
{
  procstat();
  return 0;
}
~~~

## user/ps.c

[Lines 1-13](xv6-riscv/user/ps.c#L1-L13)

~~~c
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 1) {
    fprintf(2, "Usage: ps\n");
    exit(1);
  }
  ps();
  exit(0);
}
~~~

## user/pscount.c

[Lines 1-13](xv6-riscv/user/pscount.c#L1-L13)

~~~c
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 1) {
    fprintf(2, "Usage: pscount\n");
    exit(1);
  }
  printf("Total allocated processes: %d\n", pscount());
  exit(0);
}
~~~

## user/psfilter.c

[Lines 1-27](xv6-riscv/user/psfilter.c#L1-L27)

~~~c
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 2) {
    fprintf(2, "Usage: psfilter <state>\n"
               "1 - USED\n2 - SLEEPING\n3 - RUNNABLE\n4 - RUNNING\n5 - ZOMBIE\n");
    exit(1);
  }
  int state = parseint(argv[1]);
  if (state < 1 || state > 5) {
    fprintf(2, "Error: Invalid process state.\n");
    exit(1);
  }

  int count = psfilter(state);
  if (count < 0) {
    fprintf(2, "Error: Invalid process state.\n");
    exit(1);
  }
  if (count == 0)
    printf("No matching processes found.\n");
  printf("Total matching processes: %d\n", count);
  exit(0);
}
~~~

## user/psinfo.c

[Lines 1-21](xv6-riscv/user/psinfo.c#L1-L21)

~~~c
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
~~~

## user/psstat.c

[Lines 1-13](xv6-riscv/user/psstat.c#L1-L13)

~~~c
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 1) {
    fprintf(2, "Usage: psstat\n");
    exit(1);
  }
  psstat();
  exit(0);
}
~~~

## user/pstest.c

[Lines 1-47](xv6-riscv/user/pstest.c#L1-L47)

~~~c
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
~~~

## user/sleep.c

[Lines 1-19](xv6-riscv/user/sleep.c#L1-L19)

~~~c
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
~~~

## user/user.h

[Lines 28-50](xv6-riscv/user/user.h#L28-L50)

~~~c
int sleep(int);
int ps(void);
int psinfo(int);
int psfilter(int);
int pscount(void);
int psstat(void);

// Parse a nonnegative decimal argument that fits in an int.
static inline int
parseint(const char *s)
{
  uint64 n = 0;
  if (*s == 0)
    return -1;
  for (; *s; s++) {
    if (*s < '0' || *s > '9')
      return -1;
    n = n * 10 + (*s - '0');
    if (n > 2147483647)
      return -1;
  }
  return n;
}
~~~

## user/usys.pl

[Lines 46-51](xv6-riscv/user/usys.pl#L46-L51)

~~~perl
entry("sleep");
entry("ps");
entry("psinfo");
entry("psfilter");
entry("pscount");
entry("psstat");
~~~
