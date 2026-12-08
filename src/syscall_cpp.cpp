#include "../h/syscall_c.h"
#include "../h/syscall_cpp.hpp"

void runWrapper(void* arg) {
    Thread* thread = (Thread*)arg;
    if (!thread->body) { thread->run(); }
    else { thread->body(thread->arg); }
}

Thread::Thread (void (*body)(void*), void* arg){
    this->body = body;
    this->arg = arg;
}

int Thread::start() {
    return thread_create(&myHandle, runWrapper, this);
}

void Thread::dispatch() {
   thread_dispatch();
}

int Thread::sleep(time_t t) {
    return time_sleep(t);
}

Thread::Thread(): Thread(nullptr, nullptr) {}


PeriodicThread::PeriodicThread(time_t period) : Thread(), period(period) {}

void PeriodicThread::run()  {
    while(!end) {
        periodicActivation();
        sleep(period);
    }
}

void PeriodicThread::terminate() {
    end = true;
}

Semaphore::Semaphore(unsigned int init) {
    sem_open(&myHandle, init);
}

Semaphore::~Semaphore() {
    sem_close(myHandle);
}

int Semaphore::wait() {
    return sem_wait(myHandle);
}

int Semaphore::signal() {
    return sem_signal(myHandle);
}

int Semaphore::timedWait (time_t time) {
    return sem_timedwait(myHandle, time);
}

int Semaphore::tryWait() {
    return sem_trywait(myHandle);
}

char Console::getc() {
    return ::getc();
}

void Console::putc(char c) {
    return ::putc(c);
}