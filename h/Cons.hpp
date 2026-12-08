#ifndef _cons
#define _cons

#include "syscall_c.h"
#include "../test/buffer.hpp"

class Cons {
private:
    static Buffer* putcBuffer;
    static Buffer* getcBuffer;

public:
    static void init() {
        putcBuffer = new Buffer(1000);
        getcBuffer = new Buffer(1000);
    }
    static void console_handler();
    static void putcThread(void*);
    static void flush();
    static char getc();
    static void putc(char c);
};


#endif 
