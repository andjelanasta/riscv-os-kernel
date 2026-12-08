#include "../h/TCB.hpp"
#include "../h/RiscV.hpp"
#include "../h/Cons.hpp"
#include "../h/Sem.hpp"

List<TCB> TCB::finishedThreads;
List<TCB> TCB::sleepingThreads;
List<TCB> TCB::waitingWithTimeoutThreads;
List<Sem> TCB::closedSems;
TCB::Context* TCB::returnContext = nullptr;
int TCB::threadCnt = 0;
TCB* TCB::running = nullptr;
uint64 TCB::timeSliceCounter = 0;

void TCB::createThread(TCB** handle, Body body, void* arg, void* stack_space) {
    *handle = new TCB(body, arg, stack_space);
}

void TCB::idleThread(void*) {
    while(true) {
        for (TCB* t = finishedThreads.removeFirst(); t; t = finishedThreads.removeFirst()) delete t;
        if (threadCnt == 2) {
            system_mode();
            for (Sem* s = closedSems.removeFirst(); s; s = closedSems.removeFirst()) delete s;
            for (TCB* t = sleepingThreads.removeFirst(); t; t = sleepingThreads.removeFirst()) delete t;
            TCB::contextSwitch(&running->context, returnContext);
        }
        thread_dispatch();
    }
}

void TCB::yield() {
    RiscV::pushRegisters();
    TCB::dispatch();
    RiscV::popRegisters();
}

void TCB::dispatch() {

    if (!running) {
        running = Scheduler::get();
        returnContext = new Context();
        TCB::contextSwitch(returnContext, &running->context);
        system_mode();
    } else {
        if (running->state == READY) { Scheduler::put(running); }
        else if (running->state == FINISHED) { finishedThreads.addLast(running); }
        TCB* old_running = running;

        running = Scheduler::get();
        TCB::contextSwitch(&old_running->context, &running->context);
    }
}

void TCB::timeSleep(time_t t) {
    TCB* first_thread = sleepingThreads.peekFirst();
    TCB::running->timeLeftSleeping = (int)t;
    if (!first_thread) {
        sleepingThreads.addFirst(TCB::running);
    }
    else if ((int)t <= first_thread->timeLeftSleeping) {
        first_thread->timeLeftSleeping -= (int)t;
        sleepingThreads.addFirst(TCB::running);
    }
    else {
        TCB::running->timeLeftSleeping -= first_thread->timeLeftSleeping;

        sleepingThreads.toBeginning();
        while (true) {
            if (!sleepingThreads.peekNext()) {
                sleepingThreads.addLast(TCB::running);
                break;
            }
            else if (TCB::running->timeLeftSleeping - sleepingThreads.peekNext()->timeLeftSleeping <= 0) {
                sleepingThreads.peekNext()->timeLeftSleeping -= TCB::running->timeLeftSleeping;
                sleepingThreads.insertAfterIter(TCB::running);
                break;
            }
            else {
                TCB::running->timeLeftSleeping -= sleepingThreads.peekNext()->timeLeftSleeping;
            }
            sleepingThreads.nextElem();
        }
    }

    running->state = SLEEPING;
    thread_dispatch();
}

int TCB::threadExit() {
    running->state = FINISHED;
    threadCnt--;
    thread_dispatch();
    return 0;
}

void TCB::bodyWrapper() {
    if (running->body != Cons::putcThread) user_mode();
    running->body(running->arg);
    thread_exit();
}

void TCB::threadBlock() {
    TCB::running->state = TCB::State::BLOCKED;
    thread_dispatch();
}

void TCB::threadUnblock(TCB* thread) {
    thread->state = TCB::READY;
    Scheduler::put(thread);
}

void TCB::exit() {
    Cons::flush();
    system_mode();
    for (Sem* s = closedSems.removeFirst(); s; s = closedSems.removeFirst()) delete s;
    for (TCB* t = finishedThreads.removeFirst(); t; t = finishedThreads.removeFirst()) delete t;
    for (TCB* t = sleepingThreads.removeFirst(); t; t = sleepingThreads.removeFirst()) delete t;
    TCB::contextSwitch(&running->context, returnContext);
}

void TCB::insertIntoWaitingWithTimeoutThreads(time_t t) {
    TCB* first_thread = waitingWithTimeoutThreads.peekFirst();

    TCB::running->timeLeftWaiting = (int)t;

    if (!first_thread) {
        waitingWithTimeoutThreads.addFirst(TCB::running);
    }
    else if (t <= first_thread->timeLeftWaiting) {
        first_thread->timeLeftWaiting -= (int)t;
        waitingWithTimeoutThreads.addFirst(TCB::running);
    }
    else {
        TCB::running->timeLeftWaiting -= first_thread->timeLeftWaiting;

        waitingWithTimeoutThreads.toBeginning();
        while (true) {
            if (!waitingWithTimeoutThreads.peekNext()) {
                waitingWithTimeoutThreads.addLast(TCB::running);
                break;
            }
            else if (TCB::running->timeLeftWaiting - waitingWithTimeoutThreads.peekNext()->timeLeftWaiting <= 0) {
                waitingWithTimeoutThreads.peekNext()->timeLeftWaiting -= TCB::running->timeLeftWaiting;
                waitingWithTimeoutThreads.insertAfterIter(TCB::running);
                break;
            }
            else {
                TCB::running->timeLeftWaiting -= waitingWithTimeoutThreads.peekNext()->timeLeftWaiting;
            }
            waitingWithTimeoutThreads.nextElem();
        }
    }
}

// ovo moze da se pozove iako thread nije u WaitingWithTimeoutThreads
void TCB::removeFromWaitingWithTimeoutThreads(TCB* thread) {
    // prazan niz
    if (TCB::waitingWithTimeoutThreads.peekFirst() == nullptr) return;

    // ako uklanjamo nit koja je prva u redu WaitingWithTimeoutThreads
    if (TCB::waitingWithTimeoutThreads.peekFirst() == thread) {
        waitingWithTimeoutThreads.removeFirst();
        TCB::waitingWithTimeoutThreads.peekFirst()->timeLeftWaiting = thread->timeLeftSleeping;
        return;
    }
    else {
        waitingWithTimeoutThreads.toBeginning();
        while (TCB::waitingWithTimeoutThreads.peekNext() && TCB::waitingWithTimeoutThreads.peekNext() != thread) {
            waitingWithTimeoutThreads.nextElem();
        }
        // ako se thread nalazi u WaitingWithTimeoutThreads
        if (TCB::waitingWithTimeoutThreads.peekNext()) {
            waitingWithTimeoutThreads.removeNext();
            while (waitingWithTimeoutThreads.peekNext()) {
                waitingWithTimeoutThreads.peekNext()->timeLeftWaiting += thread->timeLeftWaiting;
                waitingWithTimeoutThreads.nextElem();
            }
        }
    }
}