#ifndef _syscall_h
#define _syscall_h

#include "../lib/hw.h"

#define MEM_ALLOC 0x01
#define MEM_FREE 0x02
#define THREAD_CREATE 0x11
#define THREAD_EXIT 0x12
#define THREAD_DISPATCH 0x13
#define SEM_OPEN 0x21
#define SEM_CLOSE 0x22
#define SEM_WAIT 0x23
#define SEM_SIGNAL 0x24
#define SEM_TIMEDWAIT 0x25
#define SEM_TRYWAIT 0x26
#define TIME_SLEEP 0x31
#define GETC 0x41
#define PUTC 0x42
#define USR_MODE 0x43
#define SYS_MODE 0x44

void* mem_alloc(size_t size);
int mem_free(void*);

class TCB;
typedef TCB* thread_t;
int thread_create(thread_t* handle, void(*start_routine)(void*), void* arg);
int thread_exit();
void thread_dispatch();

class Sem;
typedef Sem* sem_t;
int sem_open(sem_t* handle, unsigned init);
int sem_close(sem_t handle);
int sem_wait(sem_t id);
int sem_signal(sem_t id);
typedef unsigned long time_t;
int sem_timedwait(sem_t id, time_t timeout);
int sem_trywait(sem_t id);

int time_sleep(time_t);

const int EOF = -1;
char getc();
void putc(char);

void user_mode();
void system_mode();

#endif 