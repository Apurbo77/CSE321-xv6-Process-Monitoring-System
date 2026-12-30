# xv6 process monitor

**CSE321 · Operating Systems · BRAC University · Fall 2026 · Section 21 · Group 6**

Watch a process go to sleep, find it by PID, and see how much of xv6’s process table is in use. Five new RISC-V system calls expose the results directly in the xv6 shell.

[Boot xv6](#boot-xv6) · [Try a live experiment](#try-a-live-experiment) · [Explore commands](#explore-commands) · [Trace a system call](#trace-a-system-call) · [Browse files](#browse-files)

## Boot xv6

The [xv6-riscv folder](xv6-riscv/) already includes the patch. From the repository root, run these commands in a Linux or WSL terminal.

```sh
cd xv6-riscv
make qemu
```

Wait for `init: starting sh` and the `$` prompt. Run the monitor commands **inside xv6**. To exit QEMU, press <kbd>Ctrl</kbd> + <kbd>A</kbd>, release both keys, then press <kbd>X</kbd>.

<details>
<summary><strong>Need the build tools?</strong> Show prerequisites and version checks</summary>

The [Makefile](xv6-riscv/Makefile) uses GNU Make, a host C compiler, Perl, `bc`, a RISC-V cross-compiler with binutils, and QEMU 7.2 or newer. On Ubuntu or Debian, one installation option is

```sh
sudo apt update
sudo apt install build-essential perl bc gcc-riscv64-unknown-elf binutils-riscv64-unknown-elf qemu-system-misc
riscv64-unknown-elf-gcc --version
qemu-system-riscv64 --version
```

If your distribution provides an older QEMU package, use a newer release that meets the version check. The project defaults to one virtual CPU.

</details>

## Try a live experiment

**Can you find a sleeping process before it wakes up?** Run these lines one at a time. The trailing `&` leaves the shell free while `sleep` waits for 500 clock ticks.

```sh
pscount
sleep 500 &
psfilter 2
```

<details>
<summary><strong>1 · Find the sleeper</strong> — Which row belongs to your command?</summary>

Look for the name `sleep` in the last column. Other processes can be sleeping too. A possible result is

```text
PID     STATE           NAME
1       SLEEPING        init
2       SLEEPING        sh
6       SLEEPING        sleep
Total matching processes: 3
```

Your PIDs and counts may differ. If the timer has expired, start another background sleeper.

</details>

<details>
<summary><strong>2 · Inspect its memory</strong> — What does the PID reveal?</summary>

Replace `6` with the PID from your own `sleep` row.

```sh
psinfo 6
```

The kernel prints the PID, process name, state, and process size in bytes. The size comes from `p->sz`, which measures the user address space. If the process has exited and been reaped, the lookup reports `Error: Process not found.`

</details>

<details>
<summary><strong>3 · Check the totals</strong> — How many slots should the counts add up to?</summary>

```sh
psstat
```

Add the counts for `USED`, `SLEEPING`, `RUNNABLE`, `RUNNING`, and `ZOMBIE` to get **Allocated Processes**. Add `UNUSED` and you should get **64**, the value of [NPROC](xv6-riscv/kernel/param.h#L1).

Try `pstest 3 &` followed by `psstat`. The test parent waits for three children, each of which sleeps for 200 ticks. Run `psstat` again after the children finish. The monitor itself also occupies a slot while it runs.

</details>

## Explore commands

Select a command to open its C source.

| Command | What it shows or does |
| --- | --- |
| [`ps`](xv6-riscv/user/ps.c) | Lists the PID, abbreviated state, and name of every allocated process. |
| [`psinfo 1`](xv6-riscv/user/psinfo.c) | Looks up PID 1, the initial user process. |
| [`psfilter 2`](xv6-riscv/user/psfilter.c) | Lists sleeping processes and counts the matches. |
| [`pscount`](xv6-riscv/user/pscount.c) | Counts all allocated slots, including zombies. |
| [`psstat`](xv6-riscv/user/psstat.c) | Breaks down the process table by state and reports free slots. |
| [`pstest 3`](xv6-riscv/user/pstest.c) | Creates 1–5 children, prints their PIDs, and waits for them. |
| [`sleep 100`](xv6-riscv/user/sleep.c) | Waits for the given number of clock ticks. |

<details>
<summary><strong>Choose a filter</strong> — Map each state to its command</summary>

| Try | State | Meaning |
| --- | --- | --- |
| `psfilter 1` | USED | A slot has been allocated for a new process. |
| `psfilter 2` | SLEEPING | The process is waiting for an event. |
| `psfilter 3` | RUNNABLE | The process is ready for CPU time. |
| `psfilter 4` | RUNNING | The process is executing on a CPU. |
| `psfilter 5` | ZOMBIE | The process has exited and awaits collection by its parent. |

On the default single CPU, try `psfilter 4` and look for `psfilter` itself. To see unused slots, run `psstat`.

</details>

<details>
<summary><strong>Test input validation</strong> — Predict the result before opening</summary>

| Input | Expected response |
| --- | --- |
| `psinfo 0` | `Error: Invalid PID.` |
| `psfilter 6` | `Error: Invalid process state.` |
| `pstest 0` | `Error: Number of children must be between 1 and 5.` |
| `sleep -1` | `Error: Invalid tick count.` |

A valid filter with zero matches prints `No matching processes found.` followed by `Total matching processes: 0`.

</details>

## Trace a system call

Follow `psfilter 2` from the shell to the kernel. Each step links to the implementation.

1. [Parse the argument](xv6-riscv/user/psfilter.c). The command checks that the state is between 1 and 5.
2. [Enter the kernel](xv6-riscv/user/usys.pl#L46-L51). The generated stub loads [system call number 25](xv6-riscv/kernel/syscall.h#L24-L29) and executes `ecall`.
3. [Dispatch the call](xv6-riscv/kernel/syscall.c#L138-L142). The system call table selects [sys_psfilter](xv6-riscv/kernel/sysproc.c#L134-L140), which reads the state argument.
4. [Scan the process table](xv6-riscv/kernel/proc.c#L698-L717). The kernel locks each entry in turn, prints matching rows, and returns the count. The user program prints the total.

<details>
<summary><strong>Compare all five system calls</strong></summary>

| Number | User function | Kernel handler | Process table function |
| --- | --- | --- | --- |
| 23 | `ps()` | `sys_ps` | `procdump()` |
| 24 | `psinfo(pid)` | `sys_psinfo` | `procinfo(pid)` |
| 25 | `psfilter(state)` | `sys_psfilter` | `procfilter(state)` |
| 26 | `pscount()` | `sys_pscount` | `proccount()` |
| 27 | `psstat()` | `sys_psstat` | `procstat()` |

`sleep` reuses the existing `SYS_pause` number. `pstest` combines existing calls such as `fork`, `sleep`, and `wait`.

</details>

## Browse files

[Full xv6 source](xv6-riscv/) · [Kernel](xv6-riscv/kernel/) · [User programs](xv6-riscv/user/) · [Original patch](Project_Sec%2021_Group%206.patch) · [Lab specification](%5BFall%202026%5D%20CSE321%20Lab%20Project%20Specifications.pdf) · [xv6 license](xv6-riscv/LICENSE)

[Back to top](#xv6-process-monitor)
