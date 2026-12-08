#include "../h/syscall_c.h"
#include "../h/MemoryAllocator.hpp"

void* mem_alloc(size_t size) {
    size_t realSize = size + MemoryAllocator::size_offset;
    realSize = (realSize % MEM_BLOCK_SIZE == 0)? realSize / MEM_BLOCK_SIZE : realSize / MEM_BLOCK_SIZE + 1;
    __asm__ volatile("mv a1, %0" : : "r" (realSize));
    __asm__ volatile("mv a0, %0" : : "r" (MEM_ALLOC));
    __asm__ volatile("ecall");
    void* addr;
    __asm__ volatile("mv %0, a0" : "=r" (addr));
      return addr;
}

int mem_free(void *addr) {
    __asm__ volatile("mv a1, %0" : : "r" (addr));
    __asm__ volatile("mv a0, %0" : : "r" (MEM_FREE));
    __asm__ volatile("ecall");
    int ret;
    __asm__ volatile("mv %0, a0" : "=r" (ret));
    return ret;
}

int thread_create(thread_t* handle, void(*start_routine)(void*), void* arg) {
    uint64* stack = (uint64*) mem_alloc(DEFAULT_STACK_SIZE * sizeof(uint64));
    if (!stack) return -1;
    uint64* stack_space = stack + DEFAULT_STACK_SIZE;

    __asm__ volatile("mv a7, %0" : : "r" (stack_space));
    __asm__ volatile("mv a6, %0" : : "r" (arg));
    __asm__ volatile("mv a2, %0" : : "r" (start_routine));
    __asm__ volatile("mv a1, %0" : : "r" (handle));
    __asm__ volatile("mv a0, %0" : : "r" (THREAD_CREATE));
    __asm__ volatile("ecall");

    if (*handle) return 0;
    else return -2;
}

int thread_exit() {
    __asm__ volatile("mv a0, %0" : : "r" (THREAD_EXIT));
    __asm__ volatile("ecall");
    int ret;
    __asm__ volatile("mv %0, a0" : "=r" (ret));
    return ret;
}

void thread_dispatch() {
    __asm__ volatile("mv a0, %0" : : "r" (THREAD_DISPATCH));
    __asm__ volatile("ecall");
}

int sem_open(sem_t* handle, unsigned init) {
    __asm__ volatile("mv a2, %0" : : "r" (init));
    __asm__ volatile("mv a1, %0" : : "r" (handle));
    __asm__ volatile("mv a0, %0" : : "r" (SEM_OPEN));
    __asm__ volatile("ecall");
    if (*handle) return 0;
    else return -1;
}

int sem_close(sem_t handle) {
    __asm__ volatile("mv a1, %0" : : "r" (handle));
    __asm__ volatile("mv a0, %0" : : "r" (SEM_CLOSE));
    __asm__ volatile("ecall");
    int ret;
    __asm__ volatile("mv %0, a0" : "=r" (ret));
    return ret;
}

int sem_wait(sem_t id) {
    __asm__ volatile("mv a1, %0" : : "r" (id));
    __asm__ volatile("mv a0, %0" : : "r" (SEM_WAIT));
    __asm__ volatile("ecall");
    int ret;
    __asm__ volatile("mv %0, a0" : "=r" (ret));
    return ret;
}

int sem_signal(sem_t id) {
    __asm__ volatile("mv a1, %0" : : "r" (id));
    __asm__ volatile("mv a0, %0" : : "r" (SEM_SIGNAL));
    __asm__ volatile("ecall");
    int ret;
    __asm__ volatile("mv %0, a0" : "=r" (ret));
    return ret;
}

int sem_timedwait(sem_t id, time_t timeout) {
    __asm__ volatile("mv a2, %0" : : "r" (timeout));
    __asm__ volatile("mv a1, %0" : : "r" (id));
    __asm__ volatile("mv a0, %0" : : "r" (SEM_TIMEDWAIT));
    __asm__ volatile("ecall");
    int ret;
    __asm__ volatile("mv %0, a0" : "=r" (ret));
    return ret;
}

int sem_trywait(sem_t id) {
    __asm__ volatile("mv a1, %0" : : "r" (id));
    __asm__ volatile("mv a0, %0" : : "r" (SEM_TRYWAIT));
    __asm__ volatile("ecall");
    int ret;
    __asm__ volatile("mv %0, a0" : "=r" (ret));
    return ret;
}

int time_sleep(time_t t) {
    __asm__ volatile("mv a1, %0" : : "r" (t));
    __asm__ volatile("mv a0, %0" : : "r" (TIME_SLEEP));
    __asm__ volatile("ecall");
    return 0;
}

char getc() {
    __asm__ volatile("mv a0, %0" : : "r" (GETC));
    __asm__ volatile("ecall");

    char c;
    __asm__ volatile("mv %0, a0" : "=r" (c));
    return c;
}

void putc(char c) {
    __asm__ volatile("mv a1, %0" : : "r" (c));
    __asm__ volatile("mv a0, %0" : : "r" (PUTC));
    __asm__ volatile("ecall");
}

void user_mode() {
    __asm__ volatile("mv a0, %0" : : "r" (USR_MODE));
    __asm__ volatile("ecall");
}

void system_mode() {
    __asm__ volatile("mv a0, %0" : : "r" (SYS_MODE));
    __asm__ volatile("ecall");
}