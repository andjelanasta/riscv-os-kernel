#include "../h/RiscV.hpp"
#include "../h/MemoryAllocator.hpp"
#include "../h/Sem.hpp"
#include "../h/Cons.hpp"

#define TIMER_INTR 0x8000000000000001UL
#define CONSOLE_INTR 0x8000000000000009UL
#define ILL_INSTR 0x0000000000000002UL
#define READ_ERROR 0x0000000000000005UL
#define WRITE_ERROR 0x0000000000000007UL
#define ECALL_USER 0x0000000000000008UL
#define ECALL_SYSTEM 0x0000000000000009UL

void RiscV::handleSupervisorTrap() {
    uint64 scause = RiscV::r_scause();
    uint64 sstatus = RiscV::r_sstatus();
    uint64 sepc = RiscV::r_sepc();

    uint64 prev_a0;
    __asm__ volatile("mv %0, a0" : "=r" (prev_a0));

    switch(scause) {
        case TIMER_INTR: {
            timer_handler();
            break;
        }
        case CONSOLE_INTR: {
            Cons::console_handler();
            break;
        }
        case ILL_INSTR: {
            printString("Illegal instruction at address: ");
            printInt(sepc);
            putc('\n');
            break;
        }
        case READ_ERROR: {
            printString("Illegal read at address: ");
            printInt(sepc);
            putc('\n');
            break;
        }
        case WRITE_ERROR: {
            printString("Illegal write at address: ");
            printInt(sepc);
            putc('\n');
            break;
        }
        case ECALL_USER: {  // ecall iz korisnickog rezima
            RiscV::ecall_handler();
            sepc = sepc + 4;
            break;
        }
        case ECALL_SYSTEM: {  // ecall iz sistemskog rezima
            RiscV::ecall_handler();
            sepc = sepc + 4;
            break;
        }
        default: {
            printString("scause: ");
            printInt(scause);
            printString("\nsepc: ");
            printInt(sepc);
            printString("\n");
            break;
        }
    }

    if (scause == TIMER_INTR || scause == CONSOLE_INTR) {
        __asm__ volatile("mv a0, %0" : : "r" (prev_a0));
    }

    if (!((scause == ECALL_SYSTEM || scause == ECALL_USER) && (prev_a0 == USR_MODE || prev_a0 == SYS_MODE))) {
        RiscV::w_sstatus(sstatus);
    }

    if (!(scause == ECALL_SYSTEM || scause == ECALL_USER || scause == CONSOLE_INTR || scause == TIMER_INTR)) {
        TCB::exit();
    }

    RiscV::w_sepc(sepc);
}

void RiscV::timer_handler() {
    if (TCB::sleepingThreads.peekFirst() && TCB::sleepingThreads.peekFirst()->timeLeftSleeping != 0) {
        TCB::sleepingThreads.peekFirst()->timeLeftSleeping--;
    }
    while(TCB::sleepingThreads.peekFirst() && TCB::sleepingThreads.peekFirst()->timeLeftSleeping == 0) {
        TCB::sleepingThreads.peekFirst()->state = TCB::READY;
        TCB* thread = TCB::sleepingThreads.removeFirst();
        thread->timeSlice = DEFAULT_TIME_SLICE;
        Scheduler::put(thread);
    }

    // prolazimo kroz waitingWithTimeoutThreads i ako je nekoj istekao rok vracamo joj stanje na ready i
    // stavljamo fleg da joj je isteklo vreme
    if (TCB::waitingWithTimeoutThreads.peekFirst() && TCB::waitingWithTimeoutThreads.peekFirst()->timeLeftWaiting != 0) {
        TCB::waitingWithTimeoutThreads.peekFirst()->timeLeftWaiting--;
    }
    while(TCB::waitingWithTimeoutThreads.peekFirst() && TCB::waitingWithTimeoutThreads.peekFirst()->timeLeftWaiting == 0) {
        TCB::waitingWithTimeoutThreads.peekFirst()->state = TCB::READY;
        TCB* thread = TCB::waitingWithTimeoutThreads.removeFirst();
        thread->timedOut = true;
        Scheduler::put(thread);
    }

    if (++TCB::timeSliceCounter >= TCB::running->getTimeSlice()) {
        TCB::timeSliceCounter = 0;
        TCB::yield();
    }

    RiscV::mc_sip(RiscV::SIP_SSIP);
}

void RiscV::ecall_handler() {
    uint8 NUM;
    __asm__ volatile("mv %0, a0" : "=r" (NUM));
    switch(NUM) {
        case MEM_ALLOC: {
            size_t size;
            __asm__ volatile("mv %0, a1" : "=r" (size));
            MemoryAllocator::mem_alloc(size);   // posle ovoga nam se rezultat nalazi u a0 registru
            break;
        }
        case MEM_FREE: {
            void* addr;
            __asm__ volatile("mv %0, a1" : "=r" (addr));
            MemoryAllocator::mem_free(addr);
            break;
        }
        case THREAD_CREATE: {
            uint64* stack_space;
            void* arg;
            TCB::Body start_routine;
            thread_t* handle;
            __asm__ volatile("mv %0, a1" : "=r" (handle));
            __asm__ volatile("mv %0, a2" : "=r" (start_routine));
            __asm__ volatile("mv %0, a6" : "=r" (arg));
            __asm__ volatile("mv %0, a7" : "=r" (stack_space));

            TCB::createThread(handle, start_routine, arg, stack_space);
            break;
        }
        case THREAD_EXIT: {
            TCB::threadExit();
            break;
        }
        case THREAD_DISPATCH: {
            TCB::timeSliceCounter = 0;
            TCB::yield();
            break;
        }
        case SEM_OPEN: {
            sem_t* handle;
            unsigned init;
            __asm__ volatile("mv %0, a1" : "=r" (handle));
            __asm__ volatile("mv %0, a2" : "=r" (init));
            Sem::openSem(handle, init);
            break;
        }
        case SEM_CLOSE: {
            sem_t handle;
            __asm__ volatile("mv %0, a1" : "=r" (handle));
            Sem::closeSem(handle);
            break;
        }
        case SEM_WAIT: {
            sem_t id;
            __asm__ volatile("mv %0, a1" : "=r" (id));
            Sem::wait(id);
            break;
        }
        case SEM_SIGNAL: {
            sem_t id;
            __asm__ volatile("mv %0, a1" : "=r" (id));
            Sem::signal(id);
            break;
        }
        case SEM_TIMEDWAIT: {
            sem_t id;
            time_t timeout;
            __asm__ volatile("mv %0, a1" : "=r" (id));
            __asm__ volatile("mv %0, a2" : "=r" (timeout));
            Sem::timedWait(id, timeout);
            break;
        }
        case SEM_TRYWAIT: {
            sem_t id;
            __asm__ volatile("mv %0, a1" : "=r" (id));
            Sem::tryWait(id);
            break;
        }
        case TIME_SLEEP: {
            time_t t;
            __asm__ volatile("mv %0, a1" : "=r" (t));

            TCB::timeSleep(t);
            break;
        }
        case GETC: {
            Cons::getc();
            break;
        }
        case PUTC: {
            char c;
            __asm__ volatile("mv %0, a1" : "=r" (c));
            Cons::putc(c);
            break;
        }
        case USR_MODE: {
            uint64 sstatus = RiscV::r_sstatus();
            sstatus = sstatus & (~RiscV::SSTATUS_SPP);
            RiscV::w_sstatus(sstatus);
            break;
        }
        case SYS_MODE: {
            uint64 sstatus = RiscV::r_sstatus();
            sstatus = sstatus | RiscV::SSTATUS_SPP;
            RiscV::w_sstatus(sstatus);
            break;
        }
        default: {
            break;
        }
    }
}