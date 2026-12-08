// preuzeto sa 7. vezbi
#include "../h/Scheduler.hpp"

List<TCB> Scheduler::readyThreadQueue;

TCB* Scheduler::get() {
    return readyThreadQueue.removeFirst();
}

void Scheduler::put(TCB* thread) {
    readyThreadQueue.addLast(thread);
}