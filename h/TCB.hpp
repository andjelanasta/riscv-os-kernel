#ifndef _tcb
#define _tcb

#include "../lib/hw.h"
#include "Scheduler.hpp"
#include "list.hpp"
#include "../test/printing.hpp"

class TCB {
private:
    using Body = void(*)(void*);
    enum State {READY, SLEEPING, BLOCKED, FINISHED};
    struct Context {
        uint64 ra;
        uint64 sp;
    };

    Body body;
    void* arg;
    uint64* stack;
    Context context;
    State state;

    uint64 timeSlice;
    int timeLeftSleeping;

    uint64 timeLeftWaiting;
    bool timedOut;
    bool unblockedWithError;

    explicit TCB(Body body, void* arg, void* stack_space) :
            body(body),
            arg(arg),
            stack((uint64*)stack_space - DEFAULT_STACK_SIZE),
            context({(uint64) &bodyWrapper,
                     (uint64)((uint64*)stack_space)
                    }),
            state(READY),
            timeSlice(DEFAULT_TIME_SLICE),
            timeLeftSleeping(0)
    {
        Scheduler::put(this);
        threadCnt++;
        unblockedWithError = false;
        timeLeftWaiting = 0;
        timedOut = false;
    }

    static List<TCB> finishedThreads;
    static List<TCB> sleepingThreads;
    static List<TCB> waitingWithTimeoutThreads;
    static List<Sem> closedSems;
    static TCB::Context* returnContext;
    static int threadCnt;
    static void exit();
    static void bodyWrapper();
    static void contextSwitch(Context* oldContext, Context* newContext);
    static void dispatch();
    static void threadBlock();
    static void threadUnblock(TCB*);

    static void insertIntoWaitingWithTimeoutThreads(time_t timeout);
    static void removeFromWaitingWithTimeoutThreads(TCB* thread);

public:
    friend class Sem;
    friend class RiscV;

    static TCB* running;
    static uint64 timeSliceCounter;

    static void idleThread(void*);
    static void createThread(TCB** handle, Body body, void* arg, void* stack_space);
    static void yield();
    static void timeSleep(time_t t);
    static int threadExit();
    uint64 getTimeSlice() const { return timeSlice; }

    ~TCB() { delete[] stack; }
};

#endif 