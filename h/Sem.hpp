#ifndef _sem
#define _sem

#include "../lib/hw.h"
#include "list.hpp"
#include "TCB.hpp"

class Sem {
private:
    int val;
    bool active;
    List<TCB> blocked;

    explicit Sem(unsigned init = 1): val(init), active(true) {}

public:
    static void openSem(Sem** handle, unsigned init);
    static int closeSem(Sem* handle);

    static int wait(Sem* id);
    static int signal(Sem* id);

    static int timedWait(Sem* id, time_t timeout);
    static int tryWait(Sem* id);

    ~Sem() { if (active) closeSem(this); }
};

#endif 