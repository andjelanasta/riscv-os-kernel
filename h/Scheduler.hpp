// preuzeto sa 7. vezbi
#ifndef _scheduler
#define _scheduler

#include "list.hpp"

class TCB;

class Scheduler {
private:
    static List<TCB> readyThreadQueue;

public:
    static TCB* get();
    static void put(TCB* thread);
};

#endif 
