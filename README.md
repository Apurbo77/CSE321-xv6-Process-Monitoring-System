# xv6 process monitor

**CSE321 · Operating Systems · BRAC University · Fall 2026 · Section 21 · Group 6**

Watch a process go to sleep, find it by PID, and see how much of xv6’s process table is in use. Four new system calls complement the existing `ps` command with PID lookup, state filtering, process counts, and table statistics.

[Boot xv6](#boot-xv6) · [Try a live experiment](#try-a-live-experiment) · [Explore commands](#explore-commands) · [Trace a system call](#trace-a-system-call) · [Lab tests](#lab-tests) · [Viva practice](#viva-practice) · [Verify the patch](#verify-the-patch) · [Browse files](#browse-files)

## Boot xv6

The [xv6-riscv folder](xv6-riscv/) already includes the patch. From the repository root, run these commands in a Linux terminal (including Ubuntu in VMware or WSL).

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

```mermaid
sequenceDiagram
    participant U as psfilter command
    participant S as User stub
    participant K as Kernel dispatcher
    participant P as Process table
    U->>S: psfilter(2)
    S->>K: ecall with a7 = 25
    K->>K: sys_psfilter reads state 2 via argint
    K->>P: procfilter(2)
    P->>P: Lock each entry, print matches, release lock
    P-->>K: Match count
    K-->>S: Return count in a0
    S-->>U: Match count
    U->>U: Print total
```

Follow `psfilter 2` from the shell to the kernel. Each step links to the implementation.

1. [Parse the argument](xv6-riscv/user/psfilter.c). The command checks that the state is between 1 and 5.
2. [Enter the kernel](xv6-riscv/user/usys.pl#L46-L51). The generated stub loads [system call number 25](xv6-riscv/kernel/syscall.h#L24-L29) and executes `ecall`.
3. [Dispatch the call](xv6-riscv/kernel/syscall.c#L138-L142). The system call table selects [sys_psfilter](xv6-riscv/kernel/sysproc.c#L134-L140), which reads the state argument.
4. [Scan the process table](xv6-riscv/kernel/proc.c#L698-L717). The kernel locks each entry in turn, prints matching rows, and returns the count. The user program prints the total.

<details>
<summary><strong>Compare the existing ps call and four new calls</strong></summary>

| Number | User function | Kernel handler | Process table function |
| --- | --- | --- | --- |
| 23 | `ps()` | `sys_ps` | `procdump()` |
| 24 | `psinfo(pid)` | `sys_psinfo` | `procinfo(pid)` |
| 25 | `psfilter(state)` | `sys_psfilter` | `procfilter(state)` |
| 26 | `pscount()` | `sys_pscount` | `proccount()` |
| 27 | `psstat()` | `sys_psstat` | `procstat()` |

`sleep` reuses the existing `SYS_pause` number. `pstest` combines existing calls such as `fork`, `sleep`, and `wait`.

</details>

## Lab tests

These are the 29 expected results from section 20 of the lab specification. Run the commands inside xv6 on one CPU. Use the PIDs you observe in your session.

<details>
<summary><strong>01–07 · Existing commands and PID lookup</strong></summary>

- [ ] **01** `ps` lists allocated processes, including the running monitor.
- [ ] **02** `sleep 10` returns to the prompt after a short pause.
- [ ] **03** `psinfo 1` shows only `init` with its state and size in bytes.
- [ ] **04** Find the shell PID with `ps`, then use it in `psinfo 2`. Expect the name `sh`.
- [ ] **05** `psinfo 9999` reports a missing process if that PID is absent.
- [ ] **06** `psinfo -1` rejects a negative PID.
- [ ] **07** `psinfo` displays usage instructions.

</details>

<details>
<summary><strong>08–15 · Filters and counts</strong></summary>

- [ ] **08** `psfilter 2` shows only sleeping processes. Count the rows and compare the total.
- [ ] **09** `psfilter 4` shows the running filter itself.
- [ ] **10** `psfilter 5` lists zombies or prints a no-match message and zero.
- [ ] **11** `psfilter 9` rejects an unknown state.
- [ ] **12** `psfilter 0` rejects unused slots.
- [ ] **13** `psfilter` lists usage and all five supported states.
- [ ] **14** `pscount` includes itself. An idle system typically has three allocated slots.
- [ ] **15** `psstat` reports five allocated state counts that sum to the allocated total. Adding unused slots gives `NPROC`.

</details>

<details>
<summary><strong>16–25 · Child processes</strong></summary>

For each background test, start `pstest 3 &` and wait for all three PID messages. Save one PID for later. Restart the workload if the children finish too soon.

- [ ] **16** `pstest 1` prints one child PID and a completion message.
- [ ] **17** `pstest 3` prints three distinct child PIDs and one completion message.
- [ ] **18** Run `pscount` before starting the workload, then find the parent and children with `ps`.
- [ ] **19** Run `psinfo <pid>` on a live child. Its name should be `pstest`.
- [ ] **20** Run `psfilter 2`. Count the sleeping children and waiting parent among the matches.
- [ ] **21** Compare `pscount` before and during the workload. Expect an increase.
- [ ] **22** Run `psstat` during the workload and check both sums from test 15.
- [ ] **23** After completion, run `ps`, `pscount`, and `psstat`. Confirm the children disappeared and freed their slots.
- [ ] **24** Look up the saved child PID with `psinfo`. Expect a missing process error after collection.
- [ ] **25** `pstest 5` prints five child PIDs and completes.

</details>

<details>
<summary><strong>26–29 · Validation and stability</strong></summary>

- [ ] **26** `pstest 6` and `pstest 0` both fail before creating children.
- [ ] **27** `psinfo abc`, `psfilter abc`, and `pstest abc` each reject the input.
- [ ] **28** Run `psinfo 1`, `psfilter 2`, `pscount`, and `psstat` twice in sequence. Check for hangs or kernel panics.
- [ ] **29** Run `ps`, `sleep 10`, then `echo hello`. The shell should print `hello` and return to the prompt.

</details>

## Viva practice

<details>
<summary><strong>Why scan the table when we know the PID?</strong></summary>

Slots are reused. A PID can exceed the number of slots. [procinfo](xv6-riscv/kernel/proc.c#L678-L696) checks each allocated entry under its lock and releases that lock even on a successful early return.

</details>

<details>
<summary><strong>Can two monitoring commands disagree?</strong></summary>

Yes. Each scan locks one entry at a time. Processes can change state between observations. Each command also occupies a slot while it runs.

</details>

<details>
<summary><strong>Why does a zombie still count?</strong></summary>

After `exit`, the child retains a slot so its parent can collect its exit status. Once `wait` reaps it, xv6 can mark the slot `UNUSED`. [proccount](xv6-riscv/kernel/proc.c#L719-L731) skips only unused slots.

</details>

<details>
<summary><strong>What happens if the third fork fails?</strong></summary>

The [test parent](xv6-riscv/user/pstest.c) reports the failure, stops creating children, waits for the two it created, and exits with a failure status. Each child exits after sleeping so it never continues the parent’s loop.

</details>

<details>
<summary><strong>Why validate the state twice?</strong></summary>

The user program explains malformed input at the shell. Other programs can call the system call directly, so [procfilter](xv6-riscv/kernel/proc.c#L698-L717) also checks the range before using the state as an array index.

</details>

## Verify the patch

Use a **clean copy of the lab baseline**. Both source folders here already include the changes. From the clean copy in a Linux terminal, replace the example path and check that `git status --short` is empty before proceeding.

```sh
patch_file="/path/to/Project_Sec 21_Group 6.patch"
git status --short
git apply --check "$patch_file" &&
  git apply "$patch_file" &&
  make clean &&
  make qemu
```

If a Windows copy fails the check, inspect its line endings. Save a copy with LF endings, update `patch_file`, and retry on the clean baseline. After booting, run the [lab tests](#lab-tests). Submit only the verified patch, named `YOUR_ID.patch` using the submitting member’s student ID.

## Browse files

[Full xv6 source](xv6-riscv/) · [Patched copy](xv6-riscv-patched/) · [Patch walkthrough](xv6-patch.md) · [Kernel](xv6-riscv/kernel/) · [User programs](xv6-riscv/user/) · [Original patch](Project_Sec%2021_Group%206.patch) · [Lab specification](%5BFall%202026%5D%20CSE321%20Lab%20Project%20Specifications.pdf) · [xv6 license](xv6-riscv/LICENSE)

[Back to top](#xv6-process-monitor)
