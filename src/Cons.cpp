#include "../h/Cons.hpp"
#include "../h/RiscV.hpp"

Buffer* Cons::putcBuffer;
Buffer* Cons::getcBuffer;

void Cons::console_handler() {
    if (plic_claim() == CONSOLE_IRQ) {
        RiscV::mc_sip(RiscV::SIP_SEIP);
        while (*((char*)CONSOLE_STATUS) & CONSOLE_RX_STATUS_BIT) {
            char c = *((char*)CONSOLE_RX_DATA);
            getcBuffer->put(c);
        }
        plic_complete(CONSOLE_IRQ);
    }
}

void Cons::putcThread(void*) {
    while(true) {
        while (*((char*)CONSOLE_STATUS) & CONSOLE_TX_STATUS_BIT)  {
            if (Cons::putcBuffer->getCnt() == 0) break;
            char c = Cons::putcBuffer->get();
            *((char*)CONSOLE_TX_DATA) = c;
        }
        thread_dispatch();
    }
}

void Cons::flush() {
    while (*((char*)CONSOLE_STATUS) & CONSOLE_TX_STATUS_BIT)  {
        if (Cons::putcBuffer->getCnt() == 0) break;
        char c = Cons::putcBuffer->get();
        *((char*)CONSOLE_TX_DATA) = c;
    }
}

char Cons::getc() {
    char c = getcBuffer->get();
    return c;
}

void Cons::putc(char c) {
    putcBuffer->put(c);
}