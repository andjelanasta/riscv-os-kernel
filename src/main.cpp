#include "../h/RiscV.hpp"
#include "../h/Cons.hpp"
#include "../h/MemoryAllocator.hpp"

extern "C" void supervisorTrap();
extern void userMain();

void main() {
    MemoryAllocator::init();
    RiscV::w_stvec((uint64)&supervisorTrap);         // adresa prekidne rutine
    Cons::init();

    TCB** threads = (TCB**) MemoryAllocator::mem_alloc(3 * sizeof(TCB*));
    thread_create(&threads[0], TCB::idleThread, nullptr);
    thread_create(&threads[1], Cons::putcThread, nullptr);
    thread_create(&threads[2], (void(*)(void*))&userMain, nullptr);
    thread_dispatch();

    mem_free(threads);
    __asm__ volatile("li t0, 0x5555");
    __asm__ volatile("li t6, 0x100000");
    __asm__ volatile("sw t0, 0(t6)");
}