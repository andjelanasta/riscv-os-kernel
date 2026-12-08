# 🧵 RISC-V Multithreaded Kernel

A small **time-sharing operating system kernel** for **RISC-V (RV64)**, written in **C++ and RISC-V assembly** and run on QEMU. It runs on bare metal, with no existing OS underneath, and gives user programs preemptive threads, semaphores, sleeping, dynamic memory and buffered console I/O through a system call interface.

Project for the course **Operating Systems 1** at the School of Electrical Engineering, University of Belgrade.

## Features

| Area | What the kernel provides |
|---|---|
| **System calls** | A layered interface: C++ API → C API → `ecall` → kernel trap handler, which dispatches on an operation code |
| **Traps and interrupts** | An assembly trap routine saves and restores all 32 registers. The handler separates system calls (from user and supervisor mode), **timer** interrupts, **console** interrupts, and exceptions (illegal instruction, illegal read or write), which are reported with their address before the kernel stops |
| **Preemptive scheduling** | Each thread gets a time slice. The timer interrupt counts ticks, and when the slice runs out the running thread is **preempted** and moved to the back of the ready queue (round robin) |
| **Threads** | Create, exit, dispatch; states `READY`, `SLEEPING`, `BLOCKED`, `FINISHED`; an **idle thread** that also frees the memory of finished threads |
| **Sleeping** | `time_sleep(t)` keeps sleeping threads in a **delta list** (sorted by wake-up time, each entry stores only the difference to the previous one), so each timer tick updates just the first entry |
| **Semaphores** | `wait`, `signal`, `trywait`, `close` (blocked threads wake up with an error), and **`timedwait`** with a timeout |
| **Memory allocator** | First-fit allocator over a doubly linked **list of free segments sorted by address**, allocating in 64-byte blocks, with **merging of neighbouring free segments** on free |
| **Console driver** | **Interrupt-driven input** through the PLIC into an input buffer, and output through a buffer that a dedicated **kernel output thread** writes to the device |
| **Privilege levels** | Threads run in **user mode**, except the console output thread, which needs direct access to the device; the kernel switches modes through the `SPP` bit in `sstatus` |
| **C++ support** | `new`/`delete` use the kernel allocator; `Thread`, `PeriodicThread`, `Semaphore` and `Console` classes |

## Architecture

```
 user code ───▶ Thread, PeriodicThread, Semaphore, Console        C++ API   (syscall_cpp)
                     │
                     ▼
               mem_alloc, thread_create, sem_timedwait, ...       C API     (syscall_c)
                     │  a0 = operation code, a1.. = arguments
                     ▼
                   ecall ─────────────┐        timer ─┐     keyboard ─┐
                                      ▼               ▼               ▼
 supervisorTrap.S        save x0–x31 ──▶ RiscV::handleSupervisorTrap()
                                      │
        ┌──────────────┬──────────────┼───────────────┬─────────────────┐
        ▼              ▼              ▼               ▼                 ▼
  MemoryAllocator     TCB          Sem          timer_handler      Cons (console)
                       │                     time slice, sleep,    PLIC, buffers,
                       ▼                     timeouts              output thread
               Scheduler (FIFO ready queue) ──▶ contextSwitch.S
```

### System call codes

| Code | Call | Code | Call |
|---|---|---|---|
| `0x01` | `mem_alloc` | `0x22` | `sem_close` |
| `0x02` | `mem_free` | `0x23` | `sem_wait` |
| `0x11` | `thread_create` | `0x24` | `sem_signal` |
| `0x12` | `thread_exit` | `0x25` | `sem_timedwait` |
| `0x13` | `thread_dispatch` | `0x26` | `sem_trywait` |
| `0x21` | `sem_open` | `0x31` | `time_sleep` |
| `0x41` | `getc` | `0x42` | `putc` |
| `0x43` | switch to user mode | `0x44` | switch to supervisor mode |

The return value is placed in `a0` and written back into the saved register frame, so the calling thread finds it there after `sret`.

## How the main parts work

### Preemption and the timer
On every timer tick, `timer_handler`:
1. decreases the time left for the first sleeping thread and wakes every thread whose time has run out,
2. does the same for threads waiting on a semaphore with a timeout (they wake up with a `TIMEOUT` result),
3. increases the running thread's tick counter. When the counter reaches the time slice, it calls `yield()`, which saves the registers, switches to the next ready thread and later restores them.

### Delta list for sleeping threads
Instead of decreasing a counter in every sleeping thread on every tick, the threads are kept sorted by wake-up time, and each stores only the difference from the thread before it. A tick decreases just the first entry, and all threads whose value reaches zero wake up together.

### Memory allocator
- The heap starts as one large free segment. Free segments form a **doubly linked list sorted by address**.
- **Allocation (first fit):** the size is converted to 64-byte blocks, including an 8-byte header that stores the size. The first segment that is large enough is used, and the rest stays in the list as a smaller free segment.
- **Freeing:** the segment is inserted into the list at the correct position by address and **merged** with the next and previous segments if they are adjacent, which keeps fragmentation low.

### Console
- **Input:** when a key is pressed, the console interrupt (claimed through the PLIC) copies all available characters into an input buffer, and `getc` reads from that buffer.
- **Output:** `putc` only puts the character into an output buffer. A separate kernel thread sends characters to the device whenever it is ready to accept them, so user threads never wait for the hardware.

### Shutdown
The kernel creates the idle thread, the console output thread and the user's main thread. When only the system threads are left, the idle thread frees the remaining kernel objects and returns control to `main`, which shuts down QEMU.

## Project structure

```
h/                        headers
├── TCB.hpp               thread control block
├── Scheduler.hpp         ready queue
├── Sem.hpp               kernel semaphore
├── MemoryAllocator.hpp   heap allocator
├── Cons.hpp              console driver
├── RiscV.hpp             CSR access and bit masks (sstatus, sip, scause, stvec, sepc)
├── list.hpp              generic linked list
├── syscall_c.h           C API and system call codes
└── syscall_cpp.hpp       C++ API
src/
├── main.cpp              kernel initialisation and start-up
├── supervisorTrap.S      trap entry and exit
├── contextSwitch.S       thread context switch
├── RegistersUtil.S       save and restore registers on preemption
├── RiscV.cpp             trap handler, timer handler, system call dispatch
├── TCB.cpp, Scheduler.cpp, Sem.cpp, MemAllocator.cpp, Cons.cpp
└── syscall_c.cpp, syscall_cpp.cpp, _new.cpp
```

`Scheduler` and the `new`/`delete` operators are based on code from the course's lab exercises.

## Building and running

The kernel is built inside the course's development environment: a RISC-V GCC cross-compiler, QEMU and an xv6-based **hardware support library**. The course provides that library (`lib/`), the public tests and helper classes (`test/`) and the Makefile, so they are **not included** in this repository.

With those files in place:

```bash
make qemu
```

## Author

**Anđela Nastasijević:** [GitHub](https://github.com/andjelanasta)
