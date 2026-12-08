#include "../h/Sem.hpp"

#define SEMDEAD (-1)
#define TIMEOUT (-2)

void Sem::openSem(Sem** handle, unsigned init) {
    *handle = new Sem(init);
}

int Sem::closeSem(Sem* handle) {
    TCB::closedSems.addLast(handle);
    TCB* t;
    while ((t = handle->blocked.removeFirst()) != nullptr) {
        t->unblockedWithError = true;
        TCB::threadUnblock(t);
    }
    handle->active = false;
    return 0;
}

int Sem::wait(Sem* id) {
    if (--id->val < 0) {
        id->blocked.addLast(TCB::running);
        TCB::threadBlock();
        if (TCB::running->unblockedWithError) {
            TCB::running->unblockedWithError = false;
            return SEMDEAD;
        }
    }
    return 0;
}

int Sem::signal(Sem* id) {
    if (++id->val <= 0) {
        TCB* thread = id->blocked.removeFirst();
        if(thread) {
            TCB::removeFromWaitingWithTimeoutThreads(thread);
            TCB::threadUnblock(thread);
        }
    }
    return 0;
}

int Sem::timedWait(Sem *id, time_t timeout) {
    if (timeout <= 0) return TIMEOUT;
    if (--id->val < 0) {
        id->blocked.addLast(TCB::running);
        TCB::insertIntoWaitingWithTimeoutThreads(timeout);
        TCB::threadBlock();
        if (TCB::running->unblockedWithError) {
            TCB::running->unblockedWithError = false;
            return SEMDEAD;
        }
        if (TCB::running->timedOut) {
            TCB::running->timedOut = false; // za slucaj da sledeci put pozove samo wait(), a ne timedWait()
            return TIMEOUT;
        }
    }
    return 0;
}

int Sem::tryWait(Sem *id) {
    if (id->val <= 0) return -1;    // semafor je vec zakljucan
    if (id->val == 1) {             // ovim wait-om zakljucavamo semafor
        id->val--;
        return 0;
    }
    if (id->val > 1) {              // i posle ovog wait-a semafor ostaje otkljucan
        id->val--;
        return 1;
    }
    return 0;
}

